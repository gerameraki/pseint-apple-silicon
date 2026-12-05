#include "osdep.h"


#if defined(__WIN32__) || defined(__WIN64__)

#	include <windows.h>
#	include <tlhelp32.h>
#	include <stddef.h>
#	include <stdlib.h>
#	include <cstdio>

	typedef enum _MONITOR_DPI_TYPE { 
		MDT_EFFECTIVE_DPI  = 0,
		MDT_ANGULAR_DPI    = 1,
		MDT_RAW_DPI        = 2,
		MDT_DEFAULT        = MDT_EFFECTIVE_DPI
	} MONITOR_DPI_TYPE; // DWORD?


	void OSDep::AppInit() {
		HMODULE user32 = LoadLibrary(TEXT("user32.dll"));
		typedef BOOL (WINAPI *SetProcessDPIAwareFunc)();
		SetProcessDPIAwareFunc setDPIAware = (SetProcessDPIAwareFunc)GetProcAddress(user32,"SetProcessDPIAware");
		if (setDPIAware) setDPIAware();
		FreeLibrary(user32);
	}

	static int GetDPI_impl() {
		HMODULE shcore = LoadLibrary(TEXT("Shcore.dll"));
		if (!shcore) return 0;
		typedef HRESULT (WINAPI *GetDpiForMonitorFunc)(HMONITOR,_MONITOR_DPI_TYPE,UINT*,UINT*);
		GetDpiForMonitorFunc GetDpiForMonitor = (GetDpiForMonitorFunc)GetProcAddress(shcore,"GetDpiForMonitor");
		UINT x=0,y=0;
		if (GetDpiForMonitor)
			GetDpiForMonitor( MonitorFromWindow(GetDesktopWindow(),MONITOR_DEFAULTTOPRIMARY),MDT_EFFECTIVE_DPI, &x, &y);
		FreeLibrary(shcore);
		return x;
	}

	int OSDep::GetDPI() {
		static int x=-1;
		if (x==-1) { x = GetDPI_impl(); if (x<=0) x=96; }
		return x;
	}

#endif







#ifdef __linux__
	
#	include <cstdlib>
#	include <iostream>
#	include <list>
#	include <X11/Xlib.h>
#	include <X11/Xatom.h>

	void OSDep::AppInit() {
		
	}

	static int GetDPI_impl() {
		char *displayname = nullptr;
		Display *dpy = XOpenDisplay (displayname);
		// 25.4 mm = 1 inch
		double xres = ((((double) DisplayWidth(dpy,0)) * 25.4) / ((double) DisplayWidthMM(dpy,0)));
		//	double yres = ((((double) DisplayHeight(dpy,0)) * 25.4) / ((double) DisplayHeightMM(dpy,0)));
		int x = (int) (xres + 0.5) /*, y = (int) (yres + 0.5)*/;
		XCloseDisplay (dpy);
		return x;
	}

	int OSDep::GetDPI() {
		static int x=-1;
		if (x==-1) { x = GetDPI_impl(); if (x<=0) x=96; }
		return x;
	}

#endif








#ifdef __APPLE__

#	include <wx/app.h>
#	include <wx/version.h>
#	include <wx/font.h>
#	include <wx/filename.h>
#	include <wx/stdpaths.h>
#	include <wx/translation.h>
#	include <ApplicationServices/ApplicationServices.h>

	void OSDep::AppInit() {
		// La interfaz de PSeInt (iconos, colores de la barra de estado, paneles, etc) esta
		// pensada para un tema claro. Con wxWidgets>=3.3 la aplicacion sigue el modo oscuro
		// de macOS y muchos elementos quedan ilegibles, asi que se fuerza la apariencia clara
		// (el tema oscuro propio del editor se sigue eligiendo desde Configurar).
#		if wxCHECK_VERSION(3,3,0)
		if (wxTheApp) wxTheApp->SetAppearance(wxApp::Appearance::Light);
#		endif
		// Registrar la tipografia Inconsolata para este proceso. El Info.plist del bundle
		// (ATSApplicationFontsPath) solo vale para el ejecutable principal; la terminal,
		// el editor de diagramas, etc. son procesos aparte y sin esto caen en una fuente
		// proporcional.
		wxString dir = wxFileName(wxStandardPaths::Get().GetExecutablePath()).GetPath();
		// Textos estandar de wxWidgets en castellano (botones Si/No/Cancelar de los mensajes,
		// menu de la aplicacion, etc.). En macOS esos textos los pone wxWidgets y sin su
		// catalogo salen en ingles. Solo se cargan traducciones: no se cambia el locale de C
		// (no afecta como se leen/escriben los numeros).
		if (!wxTranslations::Get()) {
			wxFileTranslationsLoader::AddCatalogLookupPathPrefix(dir);
			wxFileTranslationsLoader::AddCatalogLookupPathPrefix(dir+"/../Resources");
			wxTranslations *tr = new wxTranslations();
			tr->SetLanguage(wxLANGUAGE_SPANISH);
			wxTranslations::Set(tr);
			tr->AddStdCatalog();
		}
		const char *candidates[] = { "/Fonts/", "/../Resources/Fonts/", "/" };
		for (const char *c : candidates) {
			wxString f = dir + c + "Inconsolata-Regular.ttf";
			if (!wxFileName::FileExists(f)) continue;
			// (wxFont::AddPrivateFont en macOS solo sirve dentro de un bundle, por eso CoreText)
			CFStringRef path = CFStringCreateWithCString(nullptr,f.utf8_str(),kCFStringEncodingUTF8);
			CFURLRef url = CFURLCreateWithFileSystemPath(nullptr,path,kCFURLPOSIXPathStyle,false);
			CTFontManagerRegisterFontsForURL(url,kCTFontManagerScopeProcess,nullptr);
			CFRelease(url); CFRelease(path);
			break;
		}
	}

	int OSDep::GetDPI() { 
		return 96; 
	}

#endif
