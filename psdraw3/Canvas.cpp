#include "GLstuff.h"
#include <iostream>
#include <wx/glcanvas.h>
#include <wx/msgdlg.h>
#include <wx/dcclient.h>
#include "Events.h"
#include "Draw.h"
#include "Global.h"
#include "Textures.h"
#include "Canvas.h"
#include "../wxPSeInt/string_conversions.h"
using namespace std;

Canvas *g_canvas = nullptr;

BEGIN_EVENT_TABLE(Canvas, wxGLCanvas)
	EVT_SIZE(Canvas::OnSize)
	EVT_PAINT(Canvas::OnPaint)
	EVT_ERASE_BACKGROUND(Canvas::OnEraseBackground)
	EVT_LEFT_DOWN(Canvas::OnMouseLeftDown)
	EVT_LEFT_UP(Canvas::OnMouseLeftUp)
	EVT_RIGHT_DOWN(Canvas::OnMouseRightDown)
	EVT_RIGHT_UP(Canvas::OnMouseRightUp)
	EVT_MIDDLE_DOWN(Canvas::OnMouseMiddleDown)
	EVT_MIDDLE_UP(Canvas::OnMouseMiddleUp)
	EVT_LEFT_DCLICK(Canvas::OnMouseDClick)
	EVT_MOTION(Canvas::OnMouseMove)
	EVT_MOUSEWHEEL(Canvas::OnMouseWheel)
	EVT_IDLE(Canvas::OnIdle)
	EVT_CHAR(Canvas::OnChar)
	EVT_KEY_DOWN(Canvas::OnKeyDown)
	EVT_KEY_UP(Canvas::OnKeyUp)
END_EVENT_TABLE()
	
static wxGLAttributes &glAttribs() {
	static wxGLAttributes atr;
	atr.DoubleBuffer().RGBA().EndList();
	return atr;
}

Canvas::Canvas(wxWindow *parent)
	: wxGLCanvas(parent,glAttribs()/*.SampleBuffers(1).Samplers(4)*/,wxID_ANY,wxDefaultPosition,wxDefaultSize,wxFULL_REPAINT_ON_RESIZE)
{
	
	g_canvas=this; m_context = new wxGLContext(this);
	mouse_buttons=modifiers=0;
}

Canvas::~Canvas() {
	delete m_context;
}


void Canvas::OnPaint(wxPaintEvent& event) {
	if (!IsShownOnScreen()) return;
	wxPaintDC dc(this); // no se usa el objeto pero es necesario que esté construido
	wxGLCanvas::SetCurrent(*m_context);
	
	static wxCursor *cursores = nullptr;
	static CURSORES old_cursor=Z_CURSOR_COUNT;
	if (!cursores) {
		glDisable(GL_DEPTH);
		int win_w,win_h;
		GetClientSize(&win_w, &win_h);
		reshape_cb(win_w,win_h);
		Texture::LoadTextures();
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
		
		/*glEnable(GL_POINT_SMOOTH); */glEnable(GL_LINE_SMOOTH); /*glEnable(GL_POLYGON_SMOOTH);*/
		cursores=new wxCursor[Z_CURSOR_COUNT];
		cursores[Z_CURSOR_INHERIT]=wxCursor(wxCURSOR_ARROW);
		cursores[Z_CURSOR_CROSSHAIR]=wxCursor(wxCURSOR_CROSS);
		cursores[Z_CURSOR_HAND]=wxCursor(wxCURSOR_HAND);
		cursores[Z_CURSOR_TEXT]=wxCursor(wxCURSOR_IBEAM);
		cursores[Z_CURSOR_DESTROY]=wxCursor(wxCURSOR_NO_ENTRY);
		cursores[Z_CURSOR_NONE]=wxCursor(wxCURSOR_SIZING);
		cursores[Z_CURSOR_MOVE]=wxCursor(wxCURSOR_SIZING);
	}
	glLineStipple(g_view.zoom,0x0707);
	
	display_cb();
	if (old_cursor!=mouse_cursor) wxSetCursor(cursores[mouse_cursor]);
	
	glFlush();
	SwapBuffers();
}

void Canvas::OnSize(wxSizeEvent& event) {
	if (!IsShownOnScreen()) return;
	SetCurrent(*m_context);
	int win_w,win_h;
	GetClientSize(&win_w, &win_h);
	reshape_cb(win_w,win_h);
	Refresh();
}

void Canvas::OnEraseBackground(wxEraseEvent& event) {
	// no hacer nada, evita flashing en MSW
}

// Toma el estado de Shift/Alt/Ctrl del propio evento de mouse. Antes solo se seguian con
// las teclas presionadas/soltadas sobre el canvas: si se soltaba Shift con el foco en otra
// ventana quedaba "trabado" y cada click duplicaba bloques o iniciaba una seleccion.
void Canvas::SyncModifiers(wxMouseEvent &event) {
	modifiers = (event.ShiftDown()?MODIFIER_SHIFT:0) | (event.AltDown()?MODIFIER_ALT:0) | (event.ControlDown()?MODIFIER_CTRL:0);
}

void Canvas::OnMouseMove(wxMouseEvent& event) {
	SyncModifiers(event);
	if (mouse_buttons)
		motion_cb(event.GetX(),event.GetY());
	else
		passive_motion_cb(event.GetX(),event.GetY());
}

void Canvas::OnMouseMiddleDown(wxMouseEvent& event) {
	SyncModifiers(event);
	mouse_buttons|=MOUSE_MIDDLE;
	mouse_cb(ZMB_MIDDLE,ZMB_DOWN,event.GetX(),event.GetY());
}

void Canvas::OnMouseMiddleUp(wxMouseEvent& event) {
	mouse_cb(ZMB_MIDDLE,ZMB_UP,event.GetX(),event.GetY());
	mouse_buttons&=~MOUSE_MIDDLE;
}

void Canvas::OnMouseWheel(wxMouseEvent& event) {
	SyncModifiers(event);
	// Los trackpads y mouse de Apple mandan muchos eventos chicos (incluso con rotacion 0)
	// y tambien desplazamiento horizontal: antes cada uno era un 10% de zoom, sin importar
	// cuanto ni hacia donde. Ahora el zoom es proporcional al desplazamiento vertical.
	int rot = event.GetWheelRotation();
	if (rot==0 or event.GetWheelAxis()!=wxMOUSE_WHEEL_VERTICAL) return;
	int delta = event.GetWheelDelta()>0 ? event.GetWheelDelta() : 120;
	double steps = double(rot<0?-rot:rot)/delta;
#ifdef __APPLE__
	steps *= 0.3; // en macOS la rotacion viene en pixeles de desplazamiento (delta=10)
#endif
	if (steps>3) steps = 3;
	g_wheel_steps = steps;
	mouse_cb(rot<0?ZMB_WHEEL_UP:ZMB_WHEEL_DOWN,ZMB_DOWN,event.GetX(),event.GetY());
	g_wheel_steps = 1;
}

void Canvas::OnMouseRightDown (wxMouseEvent & event) {
	SyncModifiers(event);
	mouse_buttons|=MOUSE_RIGHT;
	mouse_cb(ZMB_RIGHT,ZMB_DOWN,event.GetX(),event.GetY());
}

void Canvas::OnMouseRightUp (wxMouseEvent & event) {
	mouse_cb(ZMB_RIGHT,ZMB_UP,event.GetX(),event.GetY());
	mouse_buttons&=~MOUSE_RIGHT;
}

void Canvas::OnMouseLeftDown (wxMouseEvent & event) {
	SyncModifiers(event);
	mouse_buttons|=MOUSE_LEFT;
	mouse_cb(ZMB_LEFT,ZMB_DOWN,event.GetX(),event.GetY());
}

void Canvas::OnMouseLeftUp (wxMouseEvent & event) {
	mouse_cb(ZMB_LEFT,ZMB_UP,event.GetX(),event.GetY());
	mouse_buttons&=~MOUSE_LEFT;
}

void Canvas::OnIdle (wxIdleEvent & event) {
	idle_func();
	event.RequestMore(); // sin esto en gtk3 se lanza un solo idle 
}

void Canvas::OnKeyDown (wxKeyEvent & event) {
	int key=event.GetKeyCode();
	cout << "OnKeyDown::KeyCode " << key << endl;
	switch (key) {
	case WXK_SHIFT: modifiers|=MODIFIER_SHIFT; break;
	case WXK_ALT: modifiers|=MODIFIER_ALT; break;
	case WXK_CONTROL: modifiers|=MODIFIER_CTRL; break;
	default: 
		if (key>=WXK_F1&&key<=WXK_F12) keyboard_esp_cb(key);
		else if (key==WXK_LEFT||key==WXK_RIGHT||key==WXK_END||key==WXK_HOME) keyboard_esp_cb(key);
		else event.Skip();
	}
}

void Canvas::OnKeyUp (wxKeyEvent & event) {
	switch (event.GetKeyCode()) {
	case WXK_SHIFT: modifiers&=~MODIFIER_SHIFT; break;
	case WXK_ALT: modifiers&=~MODIFIER_ALT; break;
	case WXK_CONTROL: modifiers&=~MODIFIER_CTRL; break;
	default: event.Skip();
	}
}

void Canvas::OnChar (wxKeyEvent & event) {
	cout << "OnChar::KeyCode " << int(event.GetKeyCode()) << endl;
	// para letras acentuadas, enie, etc. wxWidgets puede informar solo el caracter unicode
	// (GetKeyCode da WXK_NONE); los rotulos se guardan en Latin-1, asi que sirve hasta 255
	int key = event.GetKeyCode();
	int uni = event.GetUnicodeKey();
	if ((key==WXK_NONE or key>255) and uni!=WXK_NONE and uni<256) key = uni;
	if (key==WXK_NONE or key>255) return;
	keyboard_cb(key);
}

void Canvas::OnMouseDClick (wxMouseEvent & event) {
	SyncModifiers(event);
	mouse_dcb(event.GetX(),event.GetY());
}

void Canvas::SetModifiers (unsigned int mods) {
	modifiers = mods;
}


wxImage Canvas::Capture() {
	SetCurrent(*m_context);
	double sc = GetContentScaleFactor();
	int w = GetClientSize().GetWidth()*sc, h = GetClientSize().GetHeight()*sc;
	display_cb(); glFlush();
	wxImage img(w,h);
	glPixelStorei(GL_PACK_ALIGNMENT,1);
	glReadBuffer(GL_BACK);
	glReadPixels(0,0,w,h,GL_RGB,GL_UNSIGNED_BYTE,img.GetData());
	return img.Mirror(false);
}
