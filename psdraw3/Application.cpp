#include "../wxPSeInt/autotest.h"
#include <wx/image.h>
#include "Application.h"
#include "GLstuff.h" // poner este depues de Application, sino genera errores de enlazado en un metodo de wxapp por alguna macro de algun #include
#include "MainWindow.h"
#include "Canvas.h"
#include "Version.h"
#include "Global.h"
#include "Entity.h"
#include "Comm.h"
#include "Load.h"
#include "../pseint/LangSettings.h"
#include "../wxPSeInt/osdep.h"
#include "ShapesBar.h"
#include "ToolBar.h"
#include "Trash.h"
#include "ProcessSelector.h"

LangSettings g_lang(LS_DO_NOT_INIT);

// wxGLCanvas doesn't work on Wayland
#ifdef __linux__
struct FixWaylandAndWXGLProblem { 
	FixWaylandAndWXGLProblem() { 
		setenv("GDK_BACKEND", "x11", 1); 
	} 
} fix_wayland_and_wxgl_problem;
#endif
	
bool mxApplication::OnInit() {
	AutoTest::Init("psdraw3");
	AutoTest::GLCapture() = [](){ return g_canvas ? g_canvas->Capture() : wxImage(); };
	AutoTest::StateDump() = [](){ // estado del editor y lista de entidades con su centro en pantalla
		wxString s;
		s << "modified=" << g_state.modified << " edit_on=" << g_state.edit_on << " debugging=" << g_state.debugging
		  << " panning=" << g_state.panning << " sel_ent=" << g_state.selecting_entities << " sel_zoom=" << g_state.selecting_zoom
		  << " mouse=" << (g_state.mouse?1:0) << " edit=" << (g_state.edit?1:0) << " mods=" << (g_canvas?(int)g_canvas->GetModifiers():-1)
		  << " zoom=" << g_view.zoom << " dx=" << g_view.d_dx << " dy=" << g_view.d_dy << " win=" << g_view.win_w << "x" << g_view.win_h
		  << " ns=" << g_config.nassi_shneiderman << " dark=" << g_config.dark_theme << " colors=" << g_config.shape_colors
		  << " comments=" << g_config.show_comments << " crop=" << g_config.enable_partial_text << " procs=" << (int)g_code.procesos.size() << "\n";
		int n = 0;
		for (Entity::AllIterator it = Entity::AllBegin(); it!=Entity::AllEnd(); ++it, ++n) {
			s << n << "\ttype=" << (int)it->type << (it->variante?"v":"") << "\tsx=" << int(it->d_fx*g_view.zoom) << "\tsy=" << int(g_view.win_h-(it->d_fy-it->h/2)*g_view.zoom)
			  << "\tw=" << it->w << "\th=" << it->h << (it.GetPtr()==g_state.edit?"\tEDIT":"") << (it.GetPtr()==g_state.mouse?"\tMOUSE":"")
			  << "\t'" << wxString::From8BitData(it->label.c_str()) << "'\n";
		}
		return s;
	};
	_handle_version_query("psDraw3",false);
	
	OSDep::AppInit();
	
	g_lang.Reset();
	GlobalInitPre();
	
	int id=-1, port=-1;
	string fname;
	for(int i=1;i<argc;i++) { 
		string a(argv[i]);
		if (a=="--shapecolors") g_config.shape_colors=true;
		else if (a=="--darktheme") { g_config.dark_theme=true; SetColors(); }
		else if (a=="--noedit") g_state.edit_on=false;
		else if (a=="--nocroplabels") g_config.enable_partial_text=false;
		else if (a=="--bigicons") g_config.big_icons=true;
		else if (a.size()>=5 && a.substr(0,5)=="--id=") {
			id=atoi(a.substr(5).c_str());
		} else if (a.size()>=7 && a.substr(0,7)=="--port=") {
			port=atoi(a.substr(7).c_str());
		} else if (a.substr(0,2)=="--" && g_lang.ProcessConfigLine(a.substr(2))) {
			; // done in lang.ProcessConfigLine
		} else fname=a;
	}
	g_lang.Fix();
	g_config.nassi_shneiderman = g_lang[LS_USE_NASSI_SHNEIDERMAN];
	g_config.alternative_io = g_lang[LS_USE_ALTERNATIVE_IO_SHAPES];
	GlobalInitPost();

	wxImage::AddHandler(new wxPNGHandler);
	Trash::Initialize();
	ToolBar::Initialize();
	ShapesBar::Initialize();
	ProcessSelector::Initialize();
	
	if (port!=-1 && id!=-1) {
		if (!::Connect(port,id)) g_state.edit_on=false;
	}
	if (fname.length()) Load(fname.c_str());
	else Load();
	
	new MainWindow(wxString("PSDraw - ")<<g_code.start->label.c_str());
	
	return true;
	
}

IMPLEMENT_APP(mxApplication)
