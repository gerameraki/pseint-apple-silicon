#ifndef AUTOTEST_H
#define AUTOTEST_H
// Modo de prueba automatizada (solo para diagnostico/desarrollo).
// Si la variable de entorno PSEINT_AUTOTEST apunta a un directorio, cada programa
// (wxPSeInt, psterm, psdraw3, pseval) revisa periodicamente si existe en ese
// directorio el archivo <nombre>.cmd, ejecuta los comandos que contiene (uno por
// linea) y al terminar crea <nombre>.done. Sin la variable no hace nada.
//   shot <tag>              captura cada ventana top-level visible a <nombre>-<tag>-<n>.png
//   glshot <tag>            captura el canvas OpenGL (psdraw3) a <nombre>-<tag>-gl.png
//   dump <tag>              vuelca el arbol de ventanas a <nombre>-<tag>.txt
//   menu <Menu>|<Item>      dispara un item del menu de la ventana principal (por etiqueta)
//   event <id>              dispara wxEVT_MENU con ese id numerico en la ventana principal
//   button <etiqueta>       dispara el click de un wxButton (por etiqueta o prefijo)
//   click <clase> <n>       envia click izquierdo a la n-esima ventana visible de esa clase
//   mouse <clase> <n> <x> <y>  click izquierdo en (x,y) de esa ventana
//   move|dclick <clase> <n> <x> <y>   igual que mouse, pero solo mover / doble click
//   down|up <clase> <n> <x> <y>       solo presionar / solo soltar
//   stc <texto>             inserta texto en el wxStyledTextCtrl visible (\n = salto)
//   stcset <texto>          reemplaza todo el texto del wxStyledTextCtrl visible
//   text <texto>            escribe en el wxTextCtrl enfocado/visible
//   key <codigo>            envia tecla (codigo wx) a la ventana con foco
//   endmodal <codigo>       termina el dialogo modal superior
//   close                   cierra la ventana top-level superior
//   menus <tag>             vuelca todos los items del menu (ruta, id, habilitado, tildado, atajo) a <nombre>-<tag>.txt
//   item <id>               como un click real en un item del menu: actualiza su estado (UpdateUI), se niega
//                           si esta deshabilitado, invierte el tilde si es tildable y dispara el evento
//   rclick|rdown|rup|mdown|mup <clase> <n> <x> <y>   boton derecho / medio
//   drag <clase> <n> <x0> <y0> <x1> <y1>   presionar, arrastrar en pasos y soltar (boton izquierdo)
//   wheel <clase> <n> <x> <y> <rot> [h]    rueda/trackpad con esa rotacion (h = eje horizontal)
//   mods <shift|ctrl|alt|none>...          modificadores para los proximos eventos de mouse
//   stcget <tag>            guarda el texto del editor en <nombre>-<tag>.txt
//   state <tag>             guarda el estado interno que registre el programa (ver StateDump) en <nombre>-<tag>.txt
//   nswins <tag>            (macOS) lista las ventanas nativas visibles (clase, titulo, modal) en <nombre>-<tag>.txt
//   nsbutton <titulo>       (macOS) presiona ese boton del dialogo nativo modal (alerta)
//   combo <n> <texto>       pone ese texto en el n-esimo wxComboBox visible
//   check <etiqueta>        invierte el wxCheckBox visible cuya etiqueta empieza asi (y avisa con su evento)
//   nsdismiss               (macOS) cancela el dialogo nativo abierto (panel de archivo, alerta, impresion...)
// Los comandos ns* se ejecutan directo desde el timer, para que funcionen aun dentro del
// ciclo modal de un dialogo nativo.
#include <wx/timer.h>
#include <wx/ffile.h>
#include <vector>
#include <functional>
#include <wx/textfile.h>
#include <wx/filename.h>
#include <wx/dcclient.h>
#include <wx/dcmemory.h>
#include <wx/menu.h>
#include <wx/frame.h>
#include <wx/dialog.h>
#include <wx/button.h>
#include <wx/textctrl.h>
#include <wx/utils.h>
#include <wx/app.h>
#include <wx/image.h>
#include <wx/clipbrd.h>
#include <wx/combobox.h>
#include <wx/checkbox.h>
#include <wx/dataobj.h>
#ifdef AUTOTEST_WITH_STC
#	include <wx/stc/stc.h>
#endif
#ifdef __APPLE__
#	include <objc/message.h>
#	include <objc/runtime.h>
#endif

class AutoTest : public wxTimer {
	wxString m_dir, m_name;

	static void Collect(wxWindow *w, const wxString &cls, std::vector<wxWindow*> &out) {
		if (!w->IsShown()) return;
		if (wxString(w->GetClassInfo()->GetClassName())==cls || w->GetName()==cls) out.push_back(w);
		for (wxWindowList::compatibility_iterator it=w->GetChildren().GetFirst(); it; it=it->GetNext())
			Collect(it->GetData(),cls,out);
	}
	static std::vector<wxWindow*> FindAll(const wxString &cls) {
		std::vector<wxWindow*> out;
		for (wxWindowList::compatibility_iterator it=wxTopLevelWindows.GetFirst(); it; it=it->GetNext())
			Collect(it->GetData(),cls,out);
		return out;
	}
	static wxButton *FindButton(wxWindow *w, const wxString &label) {
		if (!w->IsShown()) return nullptr;
		wxButton *b = wxDynamicCast(w,wxButton);
		if (b && b->GetLabel().StartsWith(label)) return b;
		for (wxWindowList::compatibility_iterator it=w->GetChildren().GetFirst(); it; it=it->GetNext())
			if (wxButton *r = FindButton(it->GetData(),label)) return r;
		return nullptr;
	}
	static void Dump(wxWindow *w, int depth, wxTextFile &f) {
		wxRect r = w->GetRect();
		wxString s(' ',depth*2);
		s<<w->GetClassInfo()->GetClassName()<<" name='"<<w->GetName()<<"' label='"<<w->GetLabel()<<"' "
		 <<r.x<<","<<r.y<<" "<<r.width<<"x"<<r.height
		 <<(w->IsShown()?"":" HIDDEN")<<(w->IsEnabled()?"":" DISABLED")<<(w->HasFocus()?" FOCUS":"");
		f.AddLine(s);
		for (wxWindowList::compatibility_iterator it=w->GetChildren().GetFirst(); it; it=it->GetNext())
			Dump(it->GetData(),depth+1,f);
	}
	static void DumpMenu(wxMenu *m, const wxString &path, wxTextFile &f) {
		m->UpdateUI();
		for (wxMenuItemList::compatibility_iterator it=m->GetMenuItems().GetFirst(); it; it=it->GetNext()) {
			wxMenuItem *mi = it->GetData();
			if (mi->IsSeparator()) continue;
			wxString full = path+"|"+mi->GetItemLabelText();
			if (mi->GetSubMenu()) { DumpMenu(mi->GetSubMenu(),full,f); continue; }
			wxString acc = mi->GetItemLabel().Contains("\t") ? mi->GetItemLabel().AfterFirst('\t') : wxString();
			f.AddLine(wxString::Format("%d\t%s\t%s\t%s\t%s",mi->GetId(),full,mi->IsEnabled()?"on":"OFF",
									   mi->IsCheckable()?(mi->IsChecked()?"[x]":"[ ]"):"-",acc));
		}
	}
	void WriteFile(const wxString &tag, const wxString &content) {
		wxFFile f(wxFileName(m_dir,m_name+"-"+tag+".txt").GetFullPath(),"w");
		if (f.IsOpened()) f.Write(content,wxConvUTF8);
	}
	unsigned m_mods = 0; // 1=shift 2=ctrl 4=alt
#ifdef __APPLE__
	template<class R, class... A> static R Msg(id o, const char *sel, A... a) {
		return ((R(*)(id,SEL,A...))objc_msgSend)(o,sel_registerName(sel),a...);
	}
	static id NSApp_() { return Msg<id>((id)objc_getClass("NSApplication"),"sharedApplication"); }
	static wxString NSStr(id s) { return s ? wxString::FromUTF8(Msg<const char*>(s,"UTF8String")) : wxString(); }
	wxString NSWindows() {
		wxString out; id app = NSApp_(); id wins = Msg<id>(app,"windows"); id modal = Msg<id>(app,"modalWindow");
		unsigned long n = Msg<unsigned long>(wins,"count");
		for (unsigned long i=0;i<n;i++) {
			id w = Msg<id>(wins,"objectAtIndex:",i);
			if (!Msg<BOOL>(w,"isVisible")) continue;
			out << class_getName(object_getClass(w)) << "\t'" << NSStr(Msg<id>(w,"title")) << "'"
				<< (w==modal?"\tMODAL":"") << (Msg<id>(w,"attachedSheet")?"\tHAS-SHEET":"") << (Msg<BOOL>(w,"isSheet")?"\tSHEET":"") << "\n";
		}
		return out;
	}
	static void NSCollect(id view, wxString &out, const wxString &press, bool &pressed) {
		Class btn = objc_getClass("NSButton"), txt = objc_getClass("NSTextField");
		if (Msg<BOOL>(view,"isKindOfClass:",btn)) {
			wxString t = NSStr(Msg<id>(view,"title"));
			out << "  [boton] '" << t << "'\n";
			if (!pressed && press.Len() && t==press) { pressed = true; Msg<void>(view,"performClick:",(id)nullptr); return; }
		} else if (Msg<BOOL>(view,"isKindOfClass:",txt)) {
			out << "  [texto] '" << NSStr(Msg<id>(view,"stringValue")) << "'\n";
		}
		id subs = Msg<id>(view,"subviews"); unsigned long n = Msg<unsigned long>(subs,"count");
		for (unsigned long i=0;i<n && !pressed;i++) NSCollect(Msg<id>(subs,"objectAtIndex:",i),out,press,pressed);
	}
	/// lista (o presiona, si press no esta vacio) los botones del dialogo nativo modal
	wxString NSModal(const wxString &press) {
		wxString out; bool pressed = false;
		id modal = Msg<id>(NSApp_(),"modalWindow");
		if (!modal) return "(sin dialogo modal nativo)\n";
		NSCollect(Msg<id>(modal,"contentView"),out,press,pressed);
		if (press.Len()) Log(wxString("nsbutton '")<<press<<"' "<<(pressed?"ok":"NOT FOUND"));
		return out;
	}
	void NSDismiss() {
		id app = NSApp_(); id wins = Msg<id>(app,"windows");
		unsigned long n = Msg<unsigned long>(wins,"count");
		Class save = objc_getClass("NSSavePanel");
		for (unsigned long i=0;i<n;i++) {
			id w = Msg<id>(wins,"objectAtIndex:",i);
			if (!Msg<BOOL>(w,"isVisible")) continue;
			if (Msg<BOOL>(w,"isKindOfClass:",save)) { Log(wxString("nsdismiss: cancel ")<<class_getName(object_getClass(w))); Msg<void>(w,"cancel:",(id)nullptr); return; }
		}
		if (id modal = Msg<id>(app,"modalWindow")) {
			Log(wxString("nsdismiss: abortModal ")<<class_getName(object_getClass(modal))<<" '"<<NSStr(Msg<id>(modal,"title"))<<"'");
			Msg<void>(app,"abortModal"); return;
		}
		Log("nsdismiss: no hay dialogo nativo");
	}
#endif
	wxTopLevelWindow *Top() {
		wxTopLevelWindow *top = nullptr;
		for (wxWindowList::compatibility_iterator it=wxTopLevelWindows.GetFirst(); it; it=it->GetNext()) {
			wxTopLevelWindow *t = wxDynamicCast(it->GetData(),wxTopLevelWindow);
			if (t && t->IsShown()) top = t;
		}
		return top;
	}
	void Log(const wxString &s) {
		wxFFile f(wxFileName(m_dir,m_name+".log").GetFullPath(),"a");
		if (f.IsOpened()) f.Write(s+"\n");
	}
	void Exec(wxString line) {
		wxString cmd = line.BeforeFirst(' '), arg = line.AfterFirst(' ');
		if (cmd=="shot") {
			int n=0;
			for (wxWindowList::compatibility_iterator it=wxTopLevelWindows.GetFirst(); it; it=it->GetNext()) {
				wxWindow *w = it->GetData();
				if (!w->IsShown()) continue;
				wxClientDC dc(w);
				wxBitmap bmp = dc.GetAsBitmap();
				wxString fname = wxString::Format("%s-%s-%d.png",m_name,arg,n++);
				bool ok = bmp.IsOk() && bmp.ConvertToImage().SaveFile(wxFileName(m_dir,fname).GetFullPath(),wxBITMAP_TYPE_PNG);
				Log(wxString("shot ")<<fname<<" '"<<w->GetLabel()<<"' "<<(ok?"ok":"FAILED"));
			}
		} else if (cmd=="glshot") {
			wxImage img = GLCapture() ? GLCapture()() : wxImage();
			wxString fname = wxString::Format("%s-%s-gl.png",m_name,arg);
			bool ok = img.IsOk() && img.SaveFile(wxFileName(m_dir,fname).GetFullPath(),wxBITMAP_TYPE_PNG);
			Log(wxString("glshot ")<<fname<<(ok?" ok":" FAILED"));
		} else if (cmd=="dump") {
			wxTextFile f(wxFileName(m_dir,m_name+"-"+arg+".txt").GetFullPath());
			if (f.Exists()) { f.Open(); f.Clear(); } else f.Create();
			for (wxWindowList::compatibility_iterator it=wxTopLevelWindows.GetFirst(); it; it=it->GetNext())
				Dump(it->GetData(),0,f);
			f.Write(); f.Close();
		} else if (cmd=="menu") {
			wxFrame *fr = wxDynamicCast(wxTheApp->GetTopWindow(),wxFrame);
			int id = fr && fr->GetMenuBar() ? fr->GetMenuBar()->FindMenuItem(arg.BeforeFirst('|'),arg.AfterFirst('|')) : wxNOT_FOUND;
			if (id==wxNOT_FOUND) { Log("menu NOT FOUND: "+arg); return; }
			// los items tildables se invierten antes, como haria un click real
			if (wxMenuItem *mi = fr->GetMenuBar()->FindItem(id)) if (mi->IsCheckable()) mi->Check(!mi->IsChecked());
			wxCommandEvent e(wxEVT_MENU,id); e.SetInt(1);
			fr->GetEventHandler()->ProcessEvent(e);
		} else if (cmd=="event") {
			long id=0; arg.ToLong(&id);
			wxCommandEvent e(wxEVT_MENU,id);
			wxTheApp->GetTopWindow()->GetEventHandler()->ProcessEvent(e);
		} else if (cmd=="button") {
			wxButton *b = nullptr;
			for (wxWindowList::compatibility_iterator it=wxTopLevelWindows.GetLast(); it && !b; it=it->GetPrevious())
				b = FindButton(it->GetData(),arg);
			if (!b) { Log("button NOT FOUND: "+arg); return; }
			wxCommandEvent e(wxEVT_BUTTON,b->GetId()); e.SetEventObject(b);
			b->GetEventHandler()->ProcessEvent(e);
		} else if (cmd=="mods") {
			m_mods = (arg.Contains("shift")?1:0)|(arg.Contains("ctrl")?2:0)|(arg.Contains("alt")?4:0);
		} else if (cmd=="click" || cmd=="mouse" || cmd=="move" || cmd=="dclick" || cmd=="down" || cmd=="up" || cmd=="rclick"
				   || cmd=="rdown" || cmd=="rup" || cmd=="mdown" || cmd=="mup" || cmd=="drag" || cmd=="wheel") {
			wxArrayString a = wxSplit(arg,' ');
			wxString cls = a.GetCount()>0 ? a[0] : wxString();
			long n=0,x=5,y=5,x1=0,y1=0;
			if (a.GetCount()>1) a[1].ToLong(&n);
			if (a.GetCount()>2) a[2].ToLong(&x);
			if (a.GetCount()>3) a[3].ToLong(&y);
			if (a.GetCount()>4) a[4].ToLong(&x1);
			if (a.GetCount()>5) a[5].ToLong(&y1);
			std::vector<wxWindow*> v = FindAll(cls);
			if (n>=(long)v.size()) { Log(wxString("click NOT FOUND: ")<<arg<<" (hay "<<(int)v.size()<<")"); return; }
			wxWindow *w = v[n];
			auto send = [&](wxEventType t, long px, long py, int btn_down=0) {
				wxMouseEvent e(t); e.SetPosition(wxPoint(px,py)); e.SetEventObject(w);
				e.SetShiftDown(m_mods&1); e.SetControlDown(m_mods&2); e.SetAltDown(m_mods&4);
				if (btn_down==1) e.SetLeftDown(true);
				if (t==wxEVT_MOUSEWHEEL) { e.m_wheelRotation = x1; e.m_wheelDelta = 10; e.m_linesPerAction = 1;
					e.m_wheelAxis = a.GetCount()>5 ? wxMOUSE_WHEEL_HORIZONTAL : wxMOUSE_WHEEL_VERTICAL; }
				w->GetEventHandler()->ProcessEvent(e);
			};
			if (cmd=="up") { send(wxEVT_LEFT_UP,x,y); return; }
			if (cmd=="rup") { send(wxEVT_RIGHT_UP,x,y); return; }
			if (cmd=="mup") { send(wxEVT_MIDDLE_UP,x,y); return; }
			send(wxEVT_ENTER_WINDOW,x,y); send(wxEVT_MOTION,x,y);
			if (cmd=="move") return;
			if (cmd=="wheel") { send(wxEVT_MOUSEWHEEL,x,y); return; }
			if (cmd=="down") { send(wxEVT_LEFT_DOWN,x,y); return; }
			if (cmd=="rdown") { send(wxEVT_RIGHT_DOWN,x,y); return; }
			if (cmd=="mdown") { send(wxEVT_MIDDLE_DOWN,x,y); return; }
			if (cmd=="rclick") { send(wxEVT_RIGHT_DOWN,x,y); send(wxEVT_RIGHT_UP,x,y); return; }
			if (cmd=="drag") {
				send(wxEVT_LEFT_DOWN,x,y);
				for (int i=1;i<=12;i++) send(wxEVT_MOTION,x+(x1-x)*i/12,y+(y1-y)*i/12,1);
				send(wxEVT_LEFT_UP,x1,y1); return;
			}
			send(wxEVT_LEFT_DOWN,x,y); send(wxEVT_LEFT_UP,x,y);
			if (cmd=="dclick") { send(wxEVT_LEFT_DCLICK,x,y); send(wxEVT_LEFT_UP,x,y); }
		} else if (cmd=="menus") {
			wxFrame *fr = wxDynamicCast(wxTheApp->GetTopWindow(),wxFrame);
			wxTextFile f(wxFileName(m_dir,m_name+"-"+arg+".txt").GetFullPath());
			if (f.Exists()) { f.Open(); f.Clear(); } else f.Create();
			if (fr && fr->GetMenuBar()) for (size_t i=0;i<fr->GetMenuBar()->GetMenuCount();i++)
				DumpMenu(fr->GetMenuBar()->GetMenu(i),fr->GetMenuBar()->GetMenuLabelText(i),f);
			f.Write(); f.Close();
		} else if (cmd=="item") {
			long id=0; arg.ToLong(&id);
			wxFrame *fr = wxDynamicCast(wxTheApp->GetTopWindow(),wxFrame);
			wxMenuItem *mi = fr && fr->GetMenuBar() ? fr->GetMenuBar()->FindItem(id) : nullptr;
			if (!mi) { Log("item NOT FOUND: "+arg); return; }
			if (mi->GetMenu()) mi->GetMenu()->UpdateUI();
			if (!mi->IsEnabled()) { Log("item DISABLED: "+arg+" "+mi->GetItemLabelText()); return; }
			if (mi->IsCheckable()) mi->Check(!mi->IsChecked());
			wxCommandEvent e(wxEVT_MENU,id); e.SetInt(mi->IsCheckable()?mi->IsChecked():1); e.SetEventObject(mi->GetMenu());
			Log("item fired: "+arg+" "+mi->GetItemLabelText());
			fr->GetEventHandler()->ProcessEvent(e);
		} else if (cmd=="combo") {
			long n=0; arg.BeforeFirst(' ').ToLong(&n);
			std::vector<wxWindow*> v = FindAll("wxComboBox");
			if (n>=(long)v.size()) { Log("combo NOT FOUND"); return; }
			static_cast<wxComboBox*>(v[n])->SetValue(arg.AfterFirst(' '));
		} else if (cmd=="check") {
			std::vector<wxWindow*> v = FindAll("wxCheckBox");
			for (wxWindow *w : v) if (w->GetLabel().StartsWith(arg)) {
				wxCheckBox *c = static_cast<wxCheckBox*>(w); c->SetValue(!c->GetValue());
				wxCommandEvent e(wxEVT_CHECKBOX,c->GetId()); e.SetInt(c->GetValue()); e.SetEventObject(c);
				c->GetEventHandler()->ProcessEvent(e); return;
			}
			Log("check NOT FOUND: "+arg);
		} else if (cmd=="clip") { // clip <tag>: guarda el texto del portapapeles
			wxString t = "(vacio)";
			if (wxTheClipboard->Open()) { wxTextDataObject d; if (wxTheClipboard->GetData(d)) t = d.GetText(); wxTheClipboard->Close(); }
			WriteFile(arg,t);
		} else if (cmd=="state") {
			WriteFile(arg, StateDump() ? StateDump()() : wxString("(sin StateDump)"));
#ifdef AUTOTEST_WITH_STC
		} else if (cmd=="stc" || cmd=="stcset") {
			std::vector<wxWindow*> v = FindAll("mxSource");
			if (v.empty()) v = FindAll("wxStyledTextCtrl");
			if (v.empty()) { Log("stc NOT FOUND"); return; }
			wxStyledTextCtrl *s = static_cast<wxStyledTextCtrl*>(v[0]);
			arg.Replace("\\n","\n"); arg.Replace("\\t","\t");
			if (cmd=="stcset") s->SetText(arg); else s->AddText(arg);
		} else if (cmd=="stcsel") { // stcsel <ini> <fin>: selecciona ese rango y le da el foco al editor
			std::vector<wxWindow*> v = FindAll("mxSource");
			if (v.empty()) v = FindAll("wxStyledTextCtrl");
			if (v.empty()) { Log("stc NOT FOUND"); return; }
			long a=0,b=0; arg.BeforeFirst(' ').ToLong(&a); arg.AfterFirst(' ').ToLong(&b);
			wxStyledTextCtrl *s = static_cast<wxStyledTextCtrl*>(v[0]);
			s->SetFocus(); s->SetSelection(a,b);
		} else if (cmd=="stcget") {
			std::vector<wxWindow*> v = FindAll("mxSource");
			if (v.empty()) v = FindAll("wxStyledTextCtrl");
			if (v.empty()) { WriteFile(arg,"(sin editor)"); return; }
			wxStyledTextCtrl *s = static_cast<wxStyledTextCtrl*>(v[0]);
			WriteFile(arg, wxString::Format("modified=%d lines=%d sel=%d-%d\n",(int)s->GetModify(),s->GetLineCount(),s->GetSelectionStart(),s->GetSelectionEnd())+s->GetText());
#endif
		} else if (cmd=="text") {
			wxTextCtrl *t = wxDynamicCast(wxWindow::FindFocus(),wxTextCtrl);
			if (!t) { std::vector<wxWindow*> v = FindAll("wxTextCtrl"); if (!v.empty()) t = static_cast<wxTextCtrl*>(v.back()); }
			if (!t) { Log("text NOT FOUND"); return; }
			t->SetValue(arg);
		} else if (cmd=="key") {
			long code=0; arg.ToLong(&code);
			wxWindow *w = wxWindow::FindFocus(); if (!w) w = Top();
			if (!w) return;
			wxKeyEvent d(wxEVT_KEY_DOWN); d.m_keyCode=code; d.SetEventObject(w);
			if (!w->GetEventHandler()->ProcessEvent(d)) {
				wxKeyEvent c(wxEVT_CHAR); c.m_keyCode=code; c.m_uniChar=code; c.SetEventObject(w);
				w->GetEventHandler()->ProcessEvent(c);
			}
		} else if (cmd=="endmodal") {
			long code=0; arg.ToLong(&code);
			wxDialog *d = wxDynamicCast(Top(),wxDialog);
			if (d && d->IsModal()) d->EndModal(code); else Log("endmodal: no hay dialogo modal");
		} else if (cmd=="close") {
			// nunca la ventana principal: un "close" de mas no debe terminar la aplicacion
			wxTopLevelWindow *t = Top();
			if (t && t!=wxTheApp->GetTopWindow()) t->Close(); else Log("close REFUSED: no hay dialogo/ventana secundaria");
		} else if (cmd.Len()) {
			Log("comando desconocido: "+line);
		}
	}
public:
	/// los programas con canvas OpenGL registran aqui como leer su framebuffer (comando glshot)
	static std::function<wxImage()> &GLCapture() { static std::function<wxImage()> f; return f; }
	/// cada programa puede registrar aqui un volcado de su estado interno (comando state)
	static std::function<wxString()> &StateDump() { static std::function<wxString()> f; return f; }
	AutoTest(const wxString &dir, const wxString &name) : m_dir(dir), m_name(name) { Start(150); }
	void Notify() override {
		// reentrante a proposito: un comando puede abrir un dialogo modal y los
		// siguientes archivos .cmd deben poder procesarse dentro de ese loop modal
		wxString cmdfile = wxFileName(m_dir,m_name+".cmd").GetFullPath();
		if (!wxFileName::FileExists(cmdfile)) return;
		wxArrayString lines;
		{ wxTextFile f(cmdfile); f.Open(); for (size_t i=0;i<f.GetLineCount();i++) lines.Add(f.GetLine(i)); f.Close(); }
		wxRemoveFile(cmdfile);
		wxString donefile = wxFileName(m_dir,m_name+".done").GetFullPath();
		// cada comando se encola como evento aparte (no se ejecuta dentro del callback del
		// timer): si abre un dialogo modal, el timer y los comandos siguientes siguen andando
		for (size_t i=0;i<lines.GetCount();i++) {
			wxString line = lines[i]; bool last = i+1==lines.GetCount();
#ifdef __APPLE__
			if (line.StartsWith("ns")) { // directo: tiene que andar dentro de un ciclo modal nativo
				Log("> "+line);
				if (line.StartsWith("nswins")) WriteFile(line.AfterFirst(' '),NSWindows()+NSModal(""));
				else if (line.StartsWith("nsbutton")) NSModal(line.AfterFirst(' '));
				else NSDismiss();
				if (last) { wxFFile d(donefile,"w"); }
				continue;
			}
#endif
			wxTheApp->CallAfter([this,line,last,donefile]() {
				Log("> "+line);
				if (last) { wxFFile d(donefile,"w"); }
				Exec(line);
			});
		}
	}
	static void Init(const wxString &name) {
		wxString dir;
		if (wxGetEnv("PSEINT_AUTOTEST",&dir) && wxFileName::DirExists(dir)) new AutoTest(dir,name);
	}
};

#endif
