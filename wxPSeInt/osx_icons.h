#ifndef OSX_ICONS_H
#define OSX_ICONS_H
#include <wx/bmpbndl.h>
#include <wx/string.h>
/// Icono moderno (SF Symbol del sistema) equivalente al png indicado de imgs/tools;
/// devuelve un bundle vacio (!IsOk()) si no hay equivalente. Solo con ARCH=mac.
wxBitmapBundle MacToolbarIcon(const wxString &png_name, int size);
#endif
