#ifndef MXFLATBUTTON_H
#define MXFLATBUTTON_H
// Boton dibujado a mano, con respuesta visual: se resalta al pasar el mouse, se
// "hunde" y oscurece mientras esta presionado, y al soltar hace un destello breve
// que se desvanece. Emite wxEVT_BUTTON igual que un wxButton, asi que los
// manejadores existentes (EVT_BUTTON / EVT_COMMAND_RANGE) no cambian.
// Se usa en macOS en los paneles de comandos y de operadores, donde los botones
// nativos no daban ninguna senal visible al presionarlos.
#include <wx/control.h>
#include <wx/bitmap.h>
#include <wx/timer.h>
#include <wx/dcbuffer.h>
#include <wx/dcgraph.h>
#include <wx/settings.h>

class mxFlatButton : public wxControl {
	wxString m_label;        ///< etiqueta tal como la pide el codigo (puede traer '&')
	wxString m_text;         ///< etiqueta a dibujar ("&&" -> "&", "&x" -> "x")
	wxBitmap m_bmp;
	bool m_plain;            ///< sin relleno en reposo (titulos de categoria)
	bool m_hover = false, m_pressed = false, m_toggled = false;
	double m_flash = 0;      ///< 1 al soltar, decae a 0 (animacion de salida)
	wxTimer m_timer;

	static wxColour Mix(const wxColour &a, const wxColour &b, double t) {
		return wxColour(a.Red()+(b.Red()-a.Red())*t, a.Green()+(b.Green()-a.Green())*t, a.Blue()+(b.Blue()-a.Blue())*t);
	}
	wxSize ContentSize(wxDC &dc, wxSize *text_size=nullptr) {
		dc.SetFont(GetFont());
		wxSize ts = dc.GetTextExtent(m_text);
		if (text_size) *text_size = ts;
		int w = ts.GetWidth(), h = ts.GetHeight();
		if (m_bmp.IsOk()) {
			w += m_bmp.GetLogicalWidth() + (m_text.IsEmpty()?0:8);
			if (m_bmp.GetLogicalHeight()>h) h = m_bmp.GetLogicalHeight();
		}
		return wxSize(w,h);
	}
	void OnPaint(wxPaintEvent &) {
		wxAutoBufferedPaintDC pdc(this);
		// (en macOS GetParent()->GetBackgroundColour() devuelve negro/transparente)
		wxColour back = wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE);
		pdc.SetBackground(wxBrush(back)); pdc.Clear();
		wxGCDC dc(pdc);
		const wxColour c_fill(255,255,255), c_border(190,190,190);
		const wxColour c_hover_fill(229,240,255), c_hover_border(110,155,225);
		const wxColour c_press_fill(160,196,246), c_press_border(45,100,200);
		wxColour fill = m_plain ? back : c_fill, border = m_plain ? back : c_border;
		if (m_toggled) { fill = wxColour(205,222,248); border = c_hover_border; } // boton "activado"
		if (m_hover) { fill = m_toggled ? wxColour(190,212,246) : c_hover_fill; border = c_hover_border; }
		if (m_pressed) { fill = c_press_fill; border = c_press_border; }
		else if (m_flash>0) { fill = Mix(fill,c_press_fill,m_flash); border = Mix(border,c_press_border,m_flash); }
		if (!IsEnabled()) { fill = back; border = c_border; }
		wxSize sz = GetClientSize();
		dc.SetBrush(wxBrush(fill)); dc.SetPen(wxPen(border,m_pressed?2:1));
		dc.DrawRoundedRectangle(1,1,sz.GetWidth()-2,sz.GetHeight()-2,6);
		wxSize ts; wxSize cs = ContentSize(dc,&ts);
		int off = m_pressed ? 1 : 0; // el contenido se desplaza: efecto de boton hundido
		int x = (m_plain ? 8 : (sz.GetWidth()-cs.GetWidth())/2) + off;
		if (x<4) x = 4;
		int cy = sz.GetHeight()/2 + off;
		if (m_bmp.IsOk()) {
			// deshabilitado: icono atenuado, igual que el texto
			dc.DrawBitmap(IsEnabled()?m_bmp:m_bmp.ConvertToDisabled(),x,cy-m_bmp.GetLogicalHeight()/2,true);
			x += m_bmp.GetLogicalWidth()+8;
		}
		dc.SetTextForeground(IsEnabled() ? wxColour(20,20,20) : wxColour(150,150,150));
		dc.DrawText(m_text,x,cy-ts.GetHeight()/2);
	}
	void OnEnter(wxMouseEvent &) { m_hover = true; Refresh(); }
	void OnLeave(wxMouseEvent &) { m_hover = false; if (!HasCapture()) m_pressed = false; Refresh(); }
	void OnDown(wxMouseEvent &) {
		if (!IsEnabled()) return;
		m_pressed = true; m_flash = 0; m_timer.Stop();
		if (!HasCapture()) CaptureMouse();
		Refresh(); Update(); // que se vea ya, aunque el manejador del click tarde
	}
	void OnUp(wxMouseEvent &evt) {
		if (HasCapture()) ReleaseMouse();
		if (!m_pressed) return;
		m_pressed = false;
		bool inside = wxRect(GetClientSize()).Contains(evt.GetPosition());
		m_hover = inside;
		if (inside) { m_flash = 1; m_timer.Start(16); }
		Refresh(); Update();
		if (inside) {
			wxCommandEvent e(wxEVT_BUTTON,GetId());
			e.SetEventObject(this);
			ProcessWindowEvent(e); // ojo: el manejador puede ocultar este boton
		}
	}
	void OnCaptureLost(wxMouseCaptureLostEvent &) { m_pressed = false; Refresh(); }
	void OnTimer(wxTimerEvent &) {
		m_flash -= 0.09; // ~180ms en total
		if (m_flash<=0) { m_flash = 0; m_timer.Stop(); }
		Refresh();
	}
public:
	mxFlatButton(wxWindow *parent, wxWindowID id, const wxString &label, const wxBitmap &bmp = wxNullBitmap, bool plain = false)
		: wxControl(parent,id,wxDefaultPosition,wxDefaultSize,wxBORDER_NONE), m_bmp(bmp), m_plain(plain), m_timer(this)
	{
		SetBackgroundStyle(wxBG_STYLE_PAINT);
		if (plain) SetFont(GetFont().Bold());
		SetLabel(label);
		Bind(wxEVT_PAINT,&mxFlatButton::OnPaint,this);
		Bind(wxEVT_ENTER_WINDOW,&mxFlatButton::OnEnter,this);
		Bind(wxEVT_LEAVE_WINDOW,&mxFlatButton::OnLeave,this);
		Bind(wxEVT_LEFT_DOWN,&mxFlatButton::OnDown,this);
		Bind(wxEVT_LEFT_DCLICK,&mxFlatButton::OnDown,this); // clicks rapidos seguidos
		Bind(wxEVT_LEFT_UP,&mxFlatButton::OnUp,this);
		Bind(wxEVT_MOUSE_CAPTURE_LOST,&mxFlatButton::OnCaptureLost,this);
		Bind(wxEVT_TIMER,&mxFlatButton::OnTimer,this);
	}
	~mxFlatButton() { if (HasCapture()) ReleaseMouse(); }
	void SetLabel(const wxString &label) override {
		m_label = label; m_text.Clear();
		for (size_t i=0;i<label.Len();i++) {
			if (label[i]=='&') { if (i+1<label.Len() && label[i+1]=='&') { m_text<<'&'; ++i; } }
			else m_text<<label[i];
		}
		InvalidateBestSize(); SetMinSize(GetBestSize()); Refresh();
	}
	wxString GetLabel() const override { return m_label; }
	/// cambia texto e icono a la vez (ej: Comenzar -> Detener)
	void SetContent(const wxString &label, const wxBitmap &bmp) { m_bmp = bmp; SetLabel(label); }
	/// para botones que quedan "activados" (ej: mostrar/ocultar el indice de la ayuda)
	void SetToggled(bool value) { if (m_toggled!=value) { m_toggled = value; Refresh(); } }
	bool Enable(bool enable = true) override { bool r = wxControl::Enable(enable); Refresh(); return r; }
	bool AcceptsFocus() const override { return false; } // no robarle el foco al editor
protected:
	wxSize DoGetBestSize() const override {
		wxClientDC dc(const_cast<mxFlatButton*>(this));
		wxSize cs = const_cast<mxFlatButton*>(this)->ContentSize(dc);
		int h = cs.GetHeight()+12; if (h<26) h = 26;
		return wxSize(cs.GetWidth()+(m_text.IsEmpty()?14:24),h); // solo icono: mas compacto
	}
};

#endif
