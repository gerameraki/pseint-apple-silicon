#include <iostream>
#include <wx/sizer.h>
#include <wx/toolbar.h>
#include <wx/msgdlg.h>
#include <wx/settings.h>
#include "../wxPSeInt/string_conversions.h"
#include "MainWindow.h"
#include "ToolBar.h"
#include "Canvas.h"
#include "Global.h"
#include "Load.h"
#include "Events.h"
#include "Comm.h"
#include <wx/icon.h>
#include <wx/utils.h>
#ifdef PSEINT_SF_SYMBOLS
#	include "../wxPSeInt/osx_icons.h"
#endif

MainWindow *g_main_window = nullptr;

enum { MID_MAIN = wxID_HIGHEST, MID_ZOOM, MID_FULLSCREEN, MID_STYLE, MID_COMMENTS, MID_CROPLABEL, MID_COLORS, MID_SUB, MID_RUN, MID_DEBUG, MID_EXPORT, MID_CLOSE, MID_HELP };

BEGIN_EVENT_TABLE(MainWindow, wxFrame)
//	EVT_KEY_DOWN(MainWindow::OnChar) // no hace falta, los agarra directamente el canvas
#if WIN32
	EVT_MOUSEWHEEL(MainWindow::OnMouseWheel)
#endif
	EVT_TOOL_ENTER(wxID_ANY,MainWindow::OnToolOver)
	EVT_TOOL(wxID_ANY,MainWindow::OnTool)
	EVT_CLOSE(MainWindow::OnClose)
	EVT_ACTIVATE(MainWindow::OnActivated)
END_EVENT_TABLE()

MainWindow::MainWindow(wxString title):wxFrame(nullptr,wxID_ANY,title,wxDefaultPosition,wxSize(g_view.win_w,g_view.win_h),wxDEFAULT_FRAME_STYLE) {
	
	wxIconBundle bundle;
	wxIcon icon24; icon24.CopyFromBitmap(wxBitmap("imgs/tools/24/flujo.png",wxBITMAP_TYPE_PNG)); bundle.AddIcon(icon24);
	wxIcon icon32; icon32.CopyFromBitmap(wxBitmap("imgs/tools/32/flujo.png",wxBITMAP_TYPE_PNG)); bundle.AddIcon(icon32);
	SetIcons(bundle);
	
	g_main_window=this;
	wxSizer *sizer=new wxBoxSizer(wxVERTICAL);
	
	wxToolBar *toolbar = CreateToolBar(wxTB_HORIZONTAL|wxNO_BORDER|wxTB_FLAT,wxID_ANY);
#ifdef __APPLE__
	// en macOS la barra de herramientas es nativa (va en la barra de titulo) y su
	// GetBackgroundColour() devuelve negro/transparente: usar el color de fondo del sistema
	SetColors(wxSystemSettings::GetColour(wxSYS_COLOUR_BTNFACE),
			  wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT));
#else
	SetColors(toolbar->GetBackgroundColour(),
			  wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT));
#endif
	wxBitmap abmp(g_constants.imgs_path+"tb_sub.png",wxBITMAP_TYPE_PNG);
	toolbar->SetToolBitmapSize(wxSize(abmp.GetWidth(),abmp.GetHeight()));
	// en macOS (ARCH=mac) los iconos se dibujan con SF Symbols (nitidos en Retina) y
	// cada boton lleva una ayuda emergente; en el resto se usan los PNG de siempre
	auto add_tool = [&](int id, const char *file, const char *help) {
#ifdef PSEINT_SF_SYMBOLS
		wxBitmapBundle bundle = MacToolbarIcon(file,abmp.GetWidth());
		if (bundle.IsOk()) {
			if (wxGetEnv("PSEINT_AUTOTEST",nullptr)) { // para poder revisar los iconos generados
				wxString dir; wxGetEnv("PSEINT_AUTOTEST",&dir);
				bundle.GetBitmap(wxSize(abmp.GetWidth()*2,abmp.GetHeight()*2)).ConvertToImage().SaveFile(dir+"/icon-"+file,wxBITMAP_TYPE_PNG);
			}
			toolbar->AddTool(id,"",bundle,_Z(help)); return;
		}
#endif
		toolbar->AddTool(id,"",wxBitmap(g_constants.imgs_path+file,wxBITMAP_TYPE_PNG),_Z(help));
	};
	if (g_lang[LS_ENABLE_USER_FUNCTIONS]) {
		add_tool(MID_SUB,"tb_sub.png","Elegir, crear o eliminar subprocesos");
		toolbar->AddSeparator();
	}
	add_tool(MID_RUN,"tb_run.png","Ejecutar");
	add_tool(MID_DEBUG,"tb_debug.png","Ejecutar paso a paso");
	add_tool(MID_EXPORT,"tb_save.png","Guardar el diagrama como imagen");
	toolbar->AddSeparator();
	add_tool(MID_ZOOM,"tb_zoom.png","Ajustar el zoom para ver todo el diagrama");
	add_tool(MID_FULLSCREEN,"tb_fullscreen.png","Pantalla completa");
	toolbar->AddSeparator();
	add_tool(MID_STYLE,"tb_style.png","Cambiar el tipo de diagrama (cl\341sico o Nassi-Shneiderman)");
	add_tool(MID_COMMENTS,"tb_comments.png","Mostrar/Ocultar comentarios");
	add_tool(MID_CROPLABEL,"tb_crop.png","Acortar textos muy largos");
	add_tool(MID_COLORS,"tb_colors.png","Cambiar tema de colores");
	toolbar->AddSeparator();
	add_tool(MID_HELP,"tb_help.png","Ayuda");
	add_tool(MID_CLOSE,"tb_close.png","Cerrar el editor");
	toolbar->Realize();
	sizer->Add(new Canvas(this),wxSizerFlags().Expand().Proportion(1));
	SetSizer(sizer);
	g_canvas->SetFocusFromKbd();
	Show();
}

void MainWindow::OnClose (wxCloseEvent & evt) {
	if (g_state.modified) AskForExit(); else evt.Skip();
}

//void MainWindow::SetAccelerators() {
//	wxAcceleratorEntry entries[15];
//	entries[0].Set(wxACCEL_CTRL, 'V', AID_PASTE);
//	wxAcceleratorTable accel(14, entries);
//	SetAcceleratorTable(accel);
//}

void MainWindow::OnMouseWheel (wxMouseEvent & event) {
	g_canvas->OnMouseWheel(event);
}

void MainWindow::ToggleFullScreen ( ) {
	bool fs = not g_main_window->IsFullScreen();
	g_main_window->ShowFullScreen(fs);
}

void MainWindow::AskForExit ( ) {
	int ans=wxMessageBox(_Z("Hay cambios sin aplicar al pseudocódigo.\n¿Aplicar los cambios antes de cerrar el editor?"),g_main_window->GetTitle(),wxYES_NO|wxCANCEL|wxICON_QUESTION,this);
	if (ans==wxYES) {
		Save(); SendUpdate(MO_SAVE); Salir(true);
	} else if (ans==wxNO) {
		Salir(true);
	} else {
		return;
	}
}

void MainWindow::OnToolOver (wxCommandEvent & event) {
	g_toolbar->SetSelection( MIDtoMO(event.GetSelection()) ); 
	g_canvas->Refresh();
}

void MainWindow::OnTool (wxCommandEvent & event) {
	ProcessMenu(MIDtoMO(event.GetId()));
}

int MainWindow::MIDtoMO (int mid) {
	switch(mid) {
	case MID_ZOOM: return MO_ZOOM_EXTEND;
	case MID_FULLSCREEN: return MO_TOGGLE_FULLSCREEN;
	case MID_CROPLABEL: return MO_CROP_LABELS;
	case MID_COMMENTS: return MO_TOGGLE_COMMENTS;
	case MID_STYLE: return MO_CHANGE_STYLE;
	case MID_COLORS: return MO_TOGGLE_COLORS;
	case MID_SUB: return MO_FUNCTIONS;
	case MID_RUN: return MO_RUN;
	case MID_DEBUG: return MO_DEBUG;
	case MID_EXPORT: return MO_EXPORT;
	case MID_CLOSE:return MO_CLOSE;
	case MID_HELP:return MO_HELP;
	default: return MO_NONE;
	}
}

void MainWindow::OnActivated(wxActivateEvent &event) {
	event.Skip();
	g_canvas->SetModifiers(0); // para que Alt+Tab no deje el Alt como apretado
}

