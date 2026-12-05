#include <wx/dcclient.h>
#include <wx/clrpicker.h>
#include <wx/timer.h>
#include <wx/dcmemory.h>

#include "mxSplashScreen.h"
#include "ConfigManager.h"
#include "mxUtils.h"
#ifdef __APPLE__
#	include "version.h"
#	include "fork_info.h"
#endif

BEGIN_EVENT_TABLE(mxSplashScreen, wxFrame)
	EVT_PAINT(mxSplashScreen::OnPaint)
	EVT_TIMER(wxID_ANY,mxSplashScreen::OnTimer)
	EVT_LEFT_DOWN(mxSplashScreen::OnMouse)
	EVT_CLOSE(mxSplashScreen::OnClose)
END_EVENT_TABLE()

mxSplashScreen::mxSplashScreen() : 
	wxFrame(nullptr,wxID_ANY,_T("Cargando PSeInt..."),wxDefaultPosition,wxDefaultSize, wxNO_BORDER | wxSTAY_ON_TOP | wxFRAME_NO_TASKBAR),
	m_timer(this->GetEventHandler(),wxID_ANY)
{
	m_bmp = wxBitmap(DIR_PLUS_FILE(config->images_path, (config->use_dark_theme 
														 ? "splash_dark.png" 
														 : "splash_light.png") ),wxBITMAP_TYPE_PNG);
	SetSize(m_bmp.GetWidth(),m_bmp.GetHeight());
	if (config->maximized) CenterOnScreen(); 
	else Move(config->pos_x+(config->size_x-m_bmp.GetWidth() )/2,
			  config->pos_y +(config->size_y-m_bmp.GetHeight())/2 );
	
	
	Show(true);
	Update(); // Without this, you see a blank screen for an instant (from wxSplashScreen, for WIN32)
	wxYield();
	
	m_timer.Start(3000,true);
}

void mxSplashScreen::OnPaint(wxPaintEvent& WXUNUSED(evt)) {
	wxPaintDC dc(this);
	PrepareDC(dc);
	dc.DrawBitmap(m_bmp, 0, 0, true);
#ifdef __APPLE__
	// La imagen trae dibujada una version fija (y vieja). Se tapa y se escribe la real:
	// la del codigo original mas el numero de entrega de esta adaptacion.
	const bool dark = config->use_dark_theme;
	const wxColour back = dark ? wxColour(51,51,51) : wxColour(255,255,255);
	dc.SetPen(*wxTRANSPARENT_PEN); dc.SetBrush(wxBrush(back));
	dc.DrawRectangle(150,100,m_bmp.GetWidth()-150-6,m_bmp.GetHeight()-100-5);
	wxString version; version<<"v"<<VERSION<<"-" FORK_TAG;
	wxFont font(14,wxFONTFAMILY_TELETYPE,wxFONTSTYLE_NORMAL,wxFONTWEIGHT_BOLD);
	font.SetFaceName("Menlo"); // si no existe, queda la monoespaciada por defecto
	wxSize ts;
	for (;;) { // achicar hasta que entre debajo del titulo
		dc.SetFont(font); ts = dc.GetTextExtent(version);
		if (ts.GetWidth()<=190 || font.GetPointSize()<=8) break;
		font.SetPointSize(font.GetPointSize()-1);
	}
	dc.SetTextForeground(dark ? wxColour(214,214,214) : wxColour(51,51,153));
	dc.DrawText(version,343-ts.GetWidth(),117-ts.GetHeight()/2);
#endif
}

void mxSplashScreen::OnTimer(wxTimerEvent &evt) {
	Close();
}

void mxSplashScreen::OnMouse(wxMouseEvent &evt) {
	Hide();
}

void mxSplashScreen::OnClose(wxCloseEvent &evt) {
	m_timer.Stop();
	Destroy();
}
