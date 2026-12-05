#include <cstddef>
#include "ShapesBar.h"
#include "Canvas.h"
#include "Entity.h"
#include "Global.h"
#include "Events.h"
#include "Draw.h"
#include "Text.h"
#include <wx/filefn.h>

//#define shapebar_size_min 25
//#define shapebar_size_max 150
#define no_selection 0
#define cant_shapes_in_bar 9

ShapesBar *g_shapes_bar = nullptr;

ShapesBar::ShapesBar() 
#ifdef __APPLE__
	: m_texture_retracted(g_constants.imgs_path+(wxFileExists(g_constants.imgs_path+"commands_mac.png")?"commands_mac.png":"commands.png")),
#else
	: m_texture_retracted(g_constants.imgs_path+"commands.png"),
#endif
	  m_texture_extended( g_config.nassi_shneiderman 
							? g_constants.imgs_path+"shapes_ns.png"
							: ( g_config.alternative_io 
								  ? g_constants.imgs_path+"shapes_alt.png"
								  : g_constants.imgs_path+"shapes.png" ) ),
	  m_visible(true), m_extended(false), m_fixed(false), m_width(0),
	  m_has_mouse(false), m_current_selection(no_selection)
{
	shapebar_size_min = g_config.big_icons ? 34 : 25;
	shapebar_size_max = g_config.big_icons ? 200 : 150;
}

void ShapesBar::ProcessMotion (int x, int y) {
	if (!m_visible) { m_current_selection = no_selection; return; }
	m_extended = x > g_view.win_w-m_width;
	if (m_extended) {
		m_current_selection = y/(g_view.win_h/cant_shapes_in_bar)+1;
		if (m_current_selection > cant_shapes_in_bar) m_current_selection = no_selection;
	} else {
		m_current_selection=no_selection; return;
	}
}

bool ShapesBar::ProcessMouse (int button, int state, int x, int y) {
	ProcessMotion(x,y); // ensures updated m_current_selection
	if (m_current_selection==no_selection) return false;
	if (button!=ZMB_LEFT||state!=ZMB_DOWN) return true;
	m_extended = false;
	m_flash_selection = m_current_selection; m_flash = 1; // respuesta visual al click
	
	// crear la entidad no es todavia un cambio en el diagrama (lo es recien cuando se la
	// suelta enlazada): si no, un click de mas en la barra hacia preguntar por guardar
	++g_modified_lock;
	Entity*new_entity = nullptr;
	switch (m_current_selection) {
	case 1: 
		if (not g_config.show_comments) ProcessMenu(MO_TOGGLE_COMMENTS);
		new_entity = new Entity(ET_COMENTARIO,"");
		if (g_canvas->GetModifiers()&MODIFIER_SHIFT) new_entity->variante=true;
		break;
	case 2: 
		new_entity = new Entity(ET_ASIGNAR,""); 
		if (g_canvas->GetModifiers()&MODIFIER_SHIFT) new_entity->variante=true;
		break;
	case 3: new_entity = new Entity(ET_ESCRIBIR,""); break;
	case 4: new_entity = new Entity(ET_LEER,""); break;
	case 5: new_entity = new Entity(ET_SI,""); break;
	case 6: new_entity = new Entity(ET_SEGUN,""); break;
	case 7: new_entity = new Entity(ET_MIENTRAS,""); break;
	case 8: 
		new_entity = new Entity(ET_REPETIR,""); 
		if ( g_lang[LS_ALLOW_REPEAT_WHILE] and (g_canvas->GetModifiers()&MODIFIER_SHIFT)!=g_lang[LS_PREFER_REPEAT_WHILE] ) new_entity->variante=true;
		break;
	case 9:
		new_entity = new Entity(ET_PARA,""); 
		if (g_lang[LS_ALLOW_FOR_EACH] and (g_canvas->GetModifiers()&MODIFIER_SHIFT)) new_entity->variante=true;
		break;
	}
	if (new_entity) {
		fix_mouse_coords(x,y);
		new_entity->m_x = 0; new_entity->m_y = 0;
		to_set_mouse = new_entity;
		new_entity->SetMouse();					
		new_entity->SetEdit(false);
		new_entity->SetPosition(x,y);
	}
	--g_modified_lock;
	return true;
}

#ifdef __APPLE__
// rectangulo de esquinas redondeadas (relleno + borde suavizado)
static void RoundedRect(double x0, double y0, double x1, double y1, double r, const float *fill, const float *border, float border_width) {
	static const double c[] = {1,0.924,0.707,0.383,0}; // cos de 0,22.5,45,67.5,90 grados
	double px[20], py[20]; int n = 0;
	for(int i=0;i<5;i++) { px[n]=x1-r+r*c[i];   py[n++]=y1-r+r*c[4-i]; } // sup. der.
	for(int i=0;i<5;i++) { px[n]=x0+r-r*c[4-i]; py[n++]=y1-r+r*c[i];   } // sup. izq.
	for(int i=0;i<5;i++) { px[n]=x0+r-r*c[i];   py[n++]=y0+r-r*c[4-i]; } // inf. izq.
	for(int i=0;i<5;i++) { px[n]=x1-r+r*c[4-i]; py[n++]=y0+r-r*c[i];   } // inf. der.
	glColor3fv(fill);
	glBegin(GL_POLYGON); for(int i=0;i<n;i++) glVertex2d(px[i],py[i]); glEnd();
	glLineWidth(border_width);
	glColor3fv(border);
	glBegin(GL_LINE_LOOP); for(int i=0;i<n;i++) glVertex2d(px[i],py[i]); glEnd();
}

// Barra de formas con cada figura en su propio boton (tarjeta blanca con borde),
// con los mismos colores y estados que los botones de los paneles de wxPSeInt:
// resaltado al pasar el mouse y destello al presionar.
void ShapesBar::DrawModern() {
	const float c_back[3]   = {g_colors.menu_back[0],g_colors.menu_back[1],g_colors.menu_back[2]};
	const float c_edge[3]   = {170/255.f,170/255.f,170/255.f};
	const float c_fill[3]   = {1,1,1},                         c_border[3]   = {190/255.f,190/255.f,190/255.f};
	const float c_hover[3]  = {229/255.f,240/255.f,255/255.f}, c_hover_b[3]  = {110/255.f,155/255.f,225/255.f};
	const float c_press[3]  = {160/255.f,196/255.f,246/255.f}, c_press_b[3]  = {45/255.f,100/255.f,200/255.f};
	double bx0 = g_view.win_w-m_width, bx1 = g_view.win_w;
	glColor3fv(c_back);
	glBegin(GL_QUADS);
	glVertex2d(bx0,0); glVertex2d(bx0,g_view.win_h); glVertex2d(bx1,g_view.win_h); glVertex2d(bx1,0);
	glEnd();
	glLineWidth(1); glColor3fv(c_edge);
	glBegin(GL_LINES); glVertex2d(bx0,0); glVertex2d(bx0,g_view.win_h); glEnd();
	
	if (m_extended||m_fixed||m_flash>0) {
		mouse_cursor = Z_CURSOR_INHERIT;
		double sh = double(g_view.win_h)/cant_shapes_in_bar;
		double mx = 6, my = sh>40 ? 4 : 2; // separacion entre botones
		double img_ratio = double(m_texture_extended.w)/(double(m_texture_extended.h)/cant_shapes_in_bar);
		double dth = 1.0/double(cant_shapes_in_bar);
		for(int i=0;i<cant_shapes_in_bar;i++) { // i=0 es el de mas abajo
			int sel = cant_shapes_in_bar-i;
			double x0 = bx0+mx, x1 = bx1-mx, y0 = sh*i+my, y1 = sh*(i+1)-my;
			if (x1-x0<16 || y1-y0<10) continue;
			float fill[3], border[3]; bool hover = m_visible && sel==m_current_selection;
			float t = sel==m_flash_selection ? m_flash : 0;
			for(int k=0;k<3;k++) {
				fill[k]   = hover ? c_hover[k]   : c_fill[k];
				border[k] = hover ? c_hover_b[k] : c_border[k];
				fill[k]   += (c_press[k]-fill[k])*t;
				border[k] += (c_press_b[k]-border[k])*t;
			}
			double r = y1-y0>24 ? 7 : 4;
			RoundedRect(x0,y0,x1,y1,r,fill,border,(hover||t>0)?2:1);
			// figura centrada dentro del boton, sin deformarla
			double pad = 5, off = t>0.5 ? 1 : 0; // al presionar se desplaza un pixel (boton hundido)
			double ax0 = x0+pad, ax1 = x1-pad, ay0 = y0+pad, ay1 = y1-pad;
			double aw = ax1-ax0, ah = ay1-ay0;
			if ( aw/ah > img_ratio ) { double d = (aw-ah*img_ratio)/2; ax0+=d; ax1-=d; }
			else                     { double d = (ah-aw/img_ratio)/2; ay0+=d; ay1-=d; }
			ax0+=off; ax1+=off; ay0-=off; ay1-=off;
			glEnable(GL_TEXTURE_2D);
			m_texture_extended.Select();
			if (m_visible||m_flash>0) glColor3f(1,1,1); else glColor4f(1,1,1,.5);
			glBegin(GL_QUADS);
			double th0 = dth*i, th1 = dth*(i+1);
			glTexCoord2f(0*m_texture_extended.max_s,th0*m_texture_extended.max_t); glVertex2d(ax0,ay0);
			glTexCoord2f(1*m_texture_extended.max_s,th0*m_texture_extended.max_t); glVertex2d(ax1,ay0);
			glTexCoord2f(1*m_texture_extended.max_s,th1*m_texture_extended.max_t); glVertex2d(ax1,ay1);
			glTexCoord2f(0*m_texture_extended.max_s,th1*m_texture_extended.max_t); glVertex2d(ax0,ay1);
			glEnd();
			glDisable(GL_TEXTURE_2D);
		}
	} else {
		// barra retraida: una "pestana" redondeada con el rotulo
		// el rotulo nuevo (commands_mac.png) esta al doble de resolucion, para pantallas Retina
		double ts = m_texture_retracted.w>shapebar_size_min ? 0.5 : 1;
		double tw = m_texture_retracted.w*ts, th = m_texture_retracted.h*ts;
		double x0 = bx0+2, x1 = bx0+m_width-2, yc = g_view.win_h/2.0;
		if (x1-x0>10) RoundedRect(x0,yc-th/2-8,x1,yc+th/2+8,6,c_fill,c_border,1);
		double tx = bx0+(m_width-tw)/2;
		glEnable(GL_TEXTURE_2D);
		m_texture_retracted.Select();
		glColor3f(1,1,1);
		glBegin(GL_QUADS);
		glTexCoord2f(0*m_texture_retracted.max_s,0*m_texture_retracted.max_t); glVertex2d(tx,yc-th/2);
		glTexCoord2f(1*m_texture_retracted.max_s,0*m_texture_retracted.max_t); glVertex2d(tx+tw,yc-th/2);
		glTexCoord2f(1*m_texture_retracted.max_s,1*m_texture_retracted.max_t); glVertex2d(tx+tw,yc+th/2);
		glTexCoord2f(0*m_texture_retracted.max_s,1*m_texture_retracted.max_t); glVertex2d(tx,yc+th/2);
		glEnd();
		glDisable(GL_TEXTURE_2D);
	}
	glLineWidth(g_constants.menu_line_width);
}
#endif

void ShapesBar::Draw() {
	if (m_width == 0) return;
#ifdef __APPLE__
	DrawModern();
#else
	glLineWidth(g_constants.menu_line_width);
	glColor3fv(g_colors.menu_back);
	// shapebar
	glBegin(GL_QUADS);
	glVertex2i(g_view.win_w-m_width,0);
	glVertex2i(g_view.win_w-m_width,g_view.win_h);
	glVertex2i(g_view.win_w,g_view.win_h);
	glVertex2i(g_view.win_w,0);
	glEnd();
	// shapebar
	glColor3fv(g_colors.menu_front);
	glBegin(GL_LINES);
	glVertex2i(g_view.win_w-m_width,0);
	glVertex2i(g_view.win_w-m_width,g_view.win_h);
	glEnd();
	if (m_extended||m_fixed) {
		mouse_cursor = Z_CURSOR_INHERIT;
		double sh = double(g_view.win_h)/cant_shapes_in_bar;
		// resaltado(fondo) de la entidad seleccionada
		if(m_current_selection!=no_selection) {
			glColor3fv(g_colors.menu_sel_back);
			glBegin(GL_QUADS);
			glVertex2d(g_view.win_w,        g_view.win_h-sh*(m_current_selection-1)); 
			glVertex2d(g_view.win_w-m_width,g_view.win_h-sh*(m_current_selection-1)); 
			glVertex2d(g_view.win_w-m_width,g_view.win_h-sh*(m_current_selection-0)); 
			glVertex2d(g_view.win_w,        g_view.win_h-sh*(m_current_selection-0)); 
			glEnd();
		}
		
		// imagenes de cada entidad
		glEnable(GL_TEXTURE_2D);
		m_texture_extended.Select();
		if (m_visible) glColor3f(1,1,1); 
		else glColor4f(1,1,1,.5); // dimm when fixed but not enabled
		glBegin(GL_QUADS);
		double dy=sh, th0=0, th1=1.0/double(cant_shapes_in_bar), dth=1.0/double(cant_shapes_in_bar);
		double x0=g_view.win_w-m_width, x1=g_view.win_w, y0=0, y1=double(g_view.win_h)/double(cant_shapes_in_bar); 
		double ratio = double(m_width)/double(g_view.win_h)/double(cant_shapes_in_bar);
		if (ratio>(m_texture_extended.r/8)) {
			double dx=(x1-x0)*(1-(m_texture_extended.r/8)/ratio)/2;
			x0+=dx; x1-=dx;
		} else {
			double dy=(y1-y0)*(1-ratio/(m_texture_extended.r/8))/2;
			y0+=dy; y1-=dy;
		}
		for(int i=0;i<cant_shapes_in_bar;i++) {
			glTexCoord2f(0*m_texture_extended.max_s,th0*m_texture_extended.max_t); glVertex2d(x0,y0);
			glTexCoord2f(1*m_texture_extended.max_s,th0*m_texture_extended.max_t); glVertex2d(x1,y0);
			glTexCoord2f(1*m_texture_extended.max_s,th1*m_texture_extended.max_t); glVertex2d(x1,y1);
			glTexCoord2f(0*m_texture_extended.max_s,th1*m_texture_extended.max_t); glVertex2d(x0,y1);
			y0+=dy; y1+=dy; th0+=dth; th1+=dth;
		}
		glEnd();
		glDisable(GL_TEXTURE_2D);
		// lineas que separan las entidades
		glBegin(GL_LINES);
		glColor3fv(g_colors.menu_front);
		y0 = g_view.win_h-dy;
		for(int i=0;i<cant_shapes_in_bar-1;i++,y0-=dy) {
			glVertex2d(g_view.win_w-m_width,y0);
			glVertex2d(g_view.win_w,y0);
		}
		glEnd();
	} else { 
		glEnable(GL_TEXTURE_2D);
		m_texture_retracted.Select();
		glColor3f(1,1,1);
		glBegin(GL_QUADS);
		glTexCoord2f(0*m_texture_retracted.max_s,0*m_texture_retracted.max_t); glVertex2i(g_view.win_w-m_width,(g_view.win_h-m_texture_retracted.h)/2);
		glTexCoord2f(1*m_texture_retracted.max_s,0*m_texture_retracted.max_t); glVertex2i(g_view.win_w-m_width+m_texture_retracted.w,(g_view.win_h-m_texture_retracted.h)/2);
		glTexCoord2f(1*m_texture_retracted.max_s,1*m_texture_retracted.max_t); glVertex2i(g_view.win_w-m_width+m_texture_retracted.w,(g_view.win_h+m_texture_retracted.h)/2);
		glTexCoord2f(0*m_texture_retracted.max_s,1*m_texture_retracted.max_t); glVertex2i(g_view.win_w-m_width,(g_view.win_h+m_texture_retracted.h)/2);
		glEnd();
		glDisable(GL_TEXTURE_2D);
	}
#endif
	
	// shapebar
	if (m_visible) {
		switch(m_current_selection) {
		case 1: 
			SetStatus(g_colors.status,"Comentario (texto libre que el interprete ignora)"); break;
		case 2: 
			if (g_canvas->GetModifiers()&MODIFIER_SHIFT) 
				SetStatus(g_colors.status,"Invocación de un subproceso");
			else
				SetStatus(g_colors.status,"Asignación/Dimensión/Definición"); 
			break;
		case 3: SetStatus(g_colors.status,"Escribir (instrucción para generar salidas)"); break;
		case 4: SetStatus(g_colors.status,"Leer (instrucción para obtener entradas)"); break;
		case 5: SetStatus(g_colors.status,"Si-Entonces (estructura condicional simple)"); break;
		case 6: SetStatus(g_colors.status,"Según (estructura de selección múltiple)"); break;
		case 7: SetStatus(g_colors.status,"Mientras (estructura repetitiva)"); break;
		case 8: 
			if ((g_canvas->GetModifiers()&MODIFIER_SHIFT)!=g_lang[LS_PREFER_REPEAT_WHILE])
				SetStatus(g_colors.status,"Repetir-Mientras que (estructura repetitiva)"); 
			else
				SetStatus(g_colors.status,"Repetir-Hasta que (estructura repetitiva)");
			break;
		case 9: 
			if (g_canvas->GetModifiers()&MODIFIER_SHIFT)
				SetStatus(g_colors.status,"Para Cada (estructura repetitiva)"); 
			else
				SetStatus(g_colors.status,"Para (estructura repetitiva)"); 
			break;
		default:;
		}
	}
}

void ShapesBar::Initialize ( ) {
	g_shapes_bar = new ShapesBar();
}


void ShapesBar::ProcessIdle ( ) {
	int dest = (m_visible||m_fixed) ? ((m_fixed||m_extended) ? shapebar_size_max : shapebar_size_min ) : 0;
	if (m_flash>0) { // mientras dura el destello del boton presionado la barra no se retrae
		m_flash -= 0.1f; if (m_flash<0) m_flash = 0;
		dest = shapebar_size_max;
	}
	interpolate(m_width, dest);
}

int ShapesBar::GetWidth() const {
	return (m_visible||m_fixed) ? ((m_fixed||m_extended) ? shapebar_size_max : shapebar_size_min ) : 0;
};
