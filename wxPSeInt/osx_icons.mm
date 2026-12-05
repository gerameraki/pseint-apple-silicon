// Iconos de la barra de herramientas para macOS, dibujados en tiempo de ejecucion a
// partir de los SF Symbols del sistema (vectoriales: nitidos en pantallas Retina).
// Solo se compila con ARCH=mac (ver Makefile). Si un simbolo no existe en la version
// de macOS en uso, se devuelve un bundle vacio y se usa el PNG de siempre.
#import <Cocoa/Cocoa.h>
#include <wx/bmpbndl.h>
#include <wx/bitmap.h>
#include <wx/colour.h>
#include <wx/string.h>
#include "osx_icons.h"

namespace {
	struct IconDef { const char *file; const char *symbols; int r,g,b; };
	// "symbols": candidatos separados por '|', se usa el primero que exista
	const int GR = 70; // gris oscuro por defecto
	const IconDef g_icons[] = {
		{"nuevo.png",        "doc.badge.plus",                                   GR,GR,GR},
		{"abrir.png",        "folder",                                           GR,GR,GR},
		{"guardar.png",      "square.and.arrow.down",                            GR,GR,GR},
		{"guardar_como.png", "square.and.arrow.down.on.square",                  GR,GR,GR},
		{"deshacer.png",     "arrow.uturn.backward",                             GR,GR,GR},
		{"rehacer.png",      "arrow.uturn.forward",                              GR,GR,GR},
		{"cortar.png",       "scissors",                                         GR,GR,GR},
		{"copiar.png",       "doc.on.doc",                                       GR,GR,GR},
		{"pegar.png",        "doc.on.clipboard|clipboard",                       GR,GR,GR},
		{"indentar.png",     "increase.indent",                                  GR,GR,GR},
		{"annotate.png",     "exclamationmark.bubble",                           190,60,50},
		{"buscar.png",       "magnifyingglass",                                  GR,GR,GR},
		{"anterior.png",     "chevron.up",                                       GR,GR,GR},
		{"siguiente.png",    "chevron.down",                                     GR,GR,GR},
		{"reemplazar.png",   "arrow.triangle.2.circlepath",                      GR,GR,GR},
		{"ejecutar.png",     "play.fill",                                        40,160,70},
		{"paso.png",         "forward.frame.fill|forward.end.fill",              225,130,20},
		{"flujo.png",        "flowchart|point.3.connected.trianglepath.dotted|arrow.triangle.branch", 60,110,200},
		{"ayuda.png",        "questionmark.circle",                              GR,GR,GR},
		// barra del editor de diagramas de flujo (psdraw3)
		{"tb_sub.png",       "rectangle.stack|square.stack",                     GR,GR,GR},
		{"tb_run.png",       "play.fill",                                        40,160,70},
		{"tb_debug.png",     "forward.frame.fill|forward.end.fill",              225,130,20},
		{"tb_save.png",      "photo.badge.arrow.down|square.and.arrow.down",     GR,GR,GR},
		{"tb_zoom.png",      "arrow.up.left.and.down.right.magnifyingglass|magnifyingglass", GR,GR,GR},
		{"tb_fullscreen.png","arrow.up.left.and.arrow.down.right",               GR,GR,GR},
		{"tb_style.png",     "rectangle.3.group|square.grid.2x2",                60,110,200},
		{"tb_comments.png",  "text.bubble",                                      GR,GR,GR},
		{"tb_crop.png",      "scissors",                                         GR,GR,GR},
		{"tb_colors.png",    "paintpalette",                                     GR,GR,GR},
		{"tb_help.png",      "questionmark.circle",                              GR,GR,GR},
		{"tb_close.png",     "xmark.circle",                                     190,60,50},
		// ventana de ayuda
		{"help_tree.png",    "sidebar.left",                                     GR,GR,GR},
		{"help_indice.png",  "house",                                            GR,GR,GR},
		{"help_anterior.png","chevron.left",                                     GR,GR,GR},
		{"help_siguiente.png","chevron.right",                                   GR,GR,GR},
		{"help_atop.png",    "pin",                                              GR,GR,GR},
		{"help_copiar.png",  "doc.on.doc",                                       GR,GR,GR},
		{"help_buscar.png",  "magnifyingglass",                                  GR,GR,GR},
		// panel de ejecucion paso a paso
		{"paso_iniciar.png", "play.fill",                                        40,160,70},
		{"paso_pausar.png",  "pause.fill",                                       GR,GR,GR},
		{"paso_un_paso.png", "forward.frame.fill|forward.end.fill",              225,130,20},
		{"paso_detener.png", "stop.fill",                                        190,60,50},
		{"paso_cerrar.png",  "xmark",                                            GR,GR,GR},
	};
}

wxBitmapBundle MacToolbarIcon(const wxString &png_name, int size) {
	if (@available(macOS 12.0, *)) {
		for (const IconDef &def : g_icons) {
			if (png_name != def.file) continue;
			NSImage *symbol = nil;
			for (NSString *name in [[NSString stringWithUTF8String:def.symbols] componentsSeparatedByString:@"|"]) {
				symbol = [NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
				if (symbol) break;
			}
			if (!symbol) return wxBitmapBundle();
			NSColor *color = [NSColor colorWithSRGBRed:def.r/255.0 green:def.g/255.0 blue:def.b/255.0 alpha:1];
			NSImageSymbolConfiguration *cfg =
				[[NSImageSymbolConfiguration configurationWithPointSize:size*0.72 weight:NSFontWeightMedium]
					configurationByApplyingConfiguration:[NSImageSymbolConfiguration configurationWithPaletteColors:@[color]]];
			symbol = [symbol imageWithSymbolConfiguration:cfg];
			if (!symbol) return wxBitmapBundle();
			// lienzo cuadrado fijo con el simbolo centrado: todos los botones del mismo tamano.
			// Al dibujarse con un bloque, se re-dibuja a la resolucion que haga falta (1x, 2x...)
			NSSize canvas = NSMakeSize(size,size);
			NSImage *img = [NSImage imageWithSize:canvas flipped:NO drawingHandler:^BOOL(NSRect rect) {
				NSSize s = symbol.size;
				CGFloat k = MIN(1.0, MIN(rect.size.width/s.width, rect.size.height/s.height));
				NSRect dst = NSMakeRect((rect.size.width-s.width*k)/2, (rect.size.height-s.height*k)/2, s.width*k, s.height*k);
				[symbol drawInRect:dst fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1];
				return YES;
			}];
			return wxBitmapBundle(wxBitmap(img));
		}
	}
	return wxBitmapBundle();
}
