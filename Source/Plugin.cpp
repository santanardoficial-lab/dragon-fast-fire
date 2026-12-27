#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <BinaryData.h>
using namespace juce;

// nombre, brillo, decaimiento(s), desafinacion, golpe, FM
struct Inst { const char* n; float br, dec, det, ham, fm; };
static const Inst insts[] = {
 {"Piano de Cola",.55f,4,.0008f,.2f,0},{"Piano Upright",.45f,2.5f,.0025f,.3f,0},{"Piano Electrico",.3f,3,.001f,.1f,1.4f},
 {"Piano Tropical",.7f,2.2f,.002f,.35f,0},{"Piano Cinematico",.4f,6,.0015f,.1f,0},
 {"Teclado Merengue",.85f,1.4f,.004f,.4f,.3f},{"Teclado Mambo",.8f,1.8f,.003f,.45f,0},{"Teclado Salsa",.75f,2,.0022f,.4f,0},
 {"Teclado Cumbia",.6f,1.3f,.005f,.2f,.6f},{"Teclado Bachata",.5f,2.8f,.0018f,.15f,.4f},
 {"Piano Dorado",.65f,3.5f,.0012f,.25f,.2f},{"Piano Dragon",.9f,3,.003f,.5f,.5f},{"Piano Epico",.7f,5,.0035f,.45f,0},
 {"Piano Brillante",.95f,3,.001f,.35f,0},{"Piano Ambiental",.25f,7,.004f,.0f,.3f}};

// nombre, instrumento, reverb, chorus, delay, drive, agudos dB
struct Pre { const char* n; int i; float rv, ch, dl, dr, hi; };
static const Pre pres[] = {
 {"MAMBO GOLD",6,.2f,.1f,0,.2f,3},{"MERENGUE CLASICO",5,.15f,.2f,0,.15f,2},{"SALSA BRILLANTE",7,.2f,.05f,0,.1f,5},
 {"CUMBIA TROPICAL",8,.2f,.35f,.1f,.1f,1},{"BACHATA ROMANTICA",9,.35f,.3f,.15f,0,0},{"PIANO DE COLA",0,.25f,0,0,0,0},
 {"PIANO UPRIGHT",1,.15f,0,0,.05f,-1},{"PIANO ELECTRICO",2,.2f,.4f,0,.1f,0},{"MAMBO PROFESIONAL",6,.18f,.08f,0,.1f,2},
 {"SALSA CON BRILLO",7,.22f,.1f,.08f,.15f,6},{"MERENGUE POWER",5,.12f,.25f,0,.45f,4},{"PIANO OSCURO",0,.35f,0,0,0,-9},
 {"PIANO CINEMATICO",4,.55f,.15f,.2f,0,-1},{"DRAGON GOLD",10,.3f,.2f,.1f,.15f,2},{"DRAGON MASTER",11,.3f,.2f,.1f,.35f,3},
 {"TROPICAL FIRE",3,.2f,.2f,.1f,.5f,4},{"MAMBO LATINO",6,.25f,.15f,.05f,.25f,1},{"PIANO DORADO",10,.3f,.1f,0,0,2},
 {"PIANO DE CONCIERTO",0,.45f,0,0,0,1},{"PIANO AMBIENTAL",14,.65f,.35f,.3f,0,-2},{"MERENGUE MODERNO",5,.2f,.45f,.15f,.3f,5},
 {"CUMBIA POWER",8,.15f,.3f,.05f,.4f,3},{"SALSA CLASICA",7,.2f,0,0,.05f,0},{"PIANO SUAVE",1,.3f,.05f,0,0,-5},
 {"PIANO BRILLANTE",13,.2f,.05f,0,.05f,6},{"PIANO EPICO",12,.6f,.2f,.2f,.2f,2},{"TROPICAL WIDE",3,.3f,.6f,.15f,.1f,2},
 {"DRAGON MAMBO",11,.22f,.15f,.08f,.3f,4},{"PIANO MASTER",0,.2f,0,0,.1f,2},{"GOLDEN STAGE",10,.4f,.25f,.12f,.1f,1}};

struct Gen { const char* n; int bpm; const char* chord; const char* bass; };
// 16 pasos = 1 compas. x = ataque
static const Gen gens[] = {
 {"Mambo",190,"x..x..x...x.x...","...x..x....x..x."},{"Merengue",140,"x.xxx.xxx.xxx.xx","x...x...x...x..."},
 {"Salsa",180,"x.x..x.x.x.x..x.","...x...x...x...x"},{"Cumbia",95,"..x...x...x...x.","x...x.x.x...x.x."},
 {"Bachata",130,"x.xxx.x.x.xxx.x.","x..xx...x..xx..."}};
static const int progs[6][4] = {{0,5,7,5},{0,7,7,0},{0,9,2,7},{-3,2,4,-3},{0,5,0,7},{-3,-5,-7,-8}};
struct Ev { float on, off; int note; float vel; };

static int makePattern(int id, int var, float swing, float inten, Ev* e) {
  const Gen& g=gens[id/5>=6 ? 0 : id/6]; const int pr=id%6; int n=0;
  for (int s=0;s<32;++s) {
    const int root=progs[pr][s/8], k=((root%12)+12)%12;
    const bool minor = k==2||k==4||k==9;
    const float t=s*.25f+((s&1) ? swing*.12f : 0), v=(.45f+.5f*inten)*((s%4)==0 ? 1.f : .82f);
    const int ch=(s+(var==1 ? 2 : 0))%16;
    if (g.chord[ch]=='x') {
      const int tones[]={0, minor?3:4, 7, 12};
      if (var==2) e[n++]={t,t+.22f,60+root+tones[s%4],v};
      else for (int j=1;j<4;++j) e[n++]={t,t+.22f,60+root+tones[j],v*.85f};
      if (var!=2) e[n++]={t,t+.22f,72+root+tones[1],v*.7f};
    }
    if (g.bass[s%16]=='x') e[n++]={t,t+.3f,36+root+((s%8)>3 ? 7 : 0),v};
  }
  return n;
}

struct Knob { const char* id; const char* n; float def; };
static const Knob ks[] = {{"att","Ataque",0},{"dec","Decaimiento",.5f},{"sus","Sostenido",.7f},{"rel","Liberacion",.25f},
 {"sens","Sensibilidad",.6f},{"curve","Curva",.5f},{"bright","Brillo",.5f},{"drive","Saturacion",.1f},
 {"rev","Reverb",.2f},{"size","Tamano",.6f},{"damp","Amortiguacion",.5f},{"cho","Chorus",.1f},{"crate","Vel. chorus",.2f},
 {"dly","Delay",0},{"dtime","Tiempo delay",.35f},{"fb","Retroalim.",.3f},{"e1","100 Hz",.5f},{"e2","500 Hz",.5f},
 {"e3","1 kHz",.5f},{"e4","5 kHz",.5f},{"e5","10 kHz",.5f},{"vol","Volumen",.7f},{"pan","Panorama",.5f},
 {"width","Ancho estereo",.6f},{"swing","Swing",0},{"inten","Intensidad",.7f}};

class Proc : public AudioProcessor {
public:
  AudioProcessorValueTreeState s; MidiKeyboardState keys;
  std::atomic<bool> playing{false}; std::atomic<float> peakL{0}, peakR{0};
  struct V { int note=0, ch=1; bool on=false, held=false, ped=false; float f=0, vel=0, t=0, mod=0, ph[7]{}, amp[7]{}, k[7]{}; ADSR env; } vs[32];
  Ev ev[256]; double beat=0, sr=44100; bool was=false, pedal=false; float expr=1; int lastPat=-1;
  IIRFilter eq[2][5]; Reverb verb; dsp::Chorus<float> cho; dsp::DelayLine<float> dl{4}; Random rnd;

  Proc() : AudioProcessor(BusesProperties().withOutput("Out",AudioChannelSet::stereo(),true)), s(*this,nullptr,"DMP",layout()) {}
  static AudioProcessorValueTreeState::ParameterLayout layout() {
    AudioProcessorValueTreeState::ParameterLayout l;
    for (auto& k : ks) l.add(std::make_unique<AudioParameterFloat>(ParameterID{k.id,1},k.n,0.f,1.f,k.def));
    StringArray i, p;
    for (auto& x : insts) i.add(x.n);
    for (auto& g : gens) for (int j=1;j<=6;++j) p.add(String(g.n)+" "+String(j)+"  ("+String(g.bpm)+" BPM, 4/4, 2 compases)");
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"inst",1},"Instrumento",i,0));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"pat",1},"Patron",p,0));
    l.add(std::make_unique<AudioParameterChoice>(ParameterID{"var",1},"Variacion",StringArray{"Variacion A","Variacion B","Variacion C"},0));
    return l;
  }
  float P(const char* id) const { return s.getRawParameterValue(id)->load(); }
  void set(const char* id, float v) { auto* q=s.getParameter(id); q->setValueNotifyingHost(q->convertTo0to1(v)); }

  void prepareToPlay(double r, int block) override {
    sr=r; keys.reset(); verb.setSampleRate(r); verb.reset();
    cho.prepare({r,(uint32)block,2});
    dl=dsp::DelayLine<float>((int)r+4); dl.prepare({r,(uint32)block,2});
    for (auto& v : vs) { v.on=false; v.env.setSampleRate(r); v.env.reset(); }
    for (auto& c : eq) for (auto& f : c) f.reset();
  }
  void releaseResources() override {}
  void noteOn(int ch, int note, float vel) {
    V* v=nullptr; for (auto& x : vs) if (!x.on) { v=&x; break; }
    if (!v) { v=&vs[0]; for (auto& x : vs) if (x.t>v->t) v=&x; }
    const Inst& in=insts[(int)P("inst")];
    const float curved=std::pow(vel,std::pow(2.f,(P("curve")-.5f)*3));
    v->note=note; v->ch=ch; v->on=v->held=true; v->ped=false; v->t=v->mod=0;
    v->f=(float)MidiMessage::getMidiNoteInHertz(note); v->vel=1-P("sens")*(1-curved);
    const float br=jlimit(.05f,1.2f,in.br*(.4f+P("bright"))*(.5f+.5f*curved));
    for (int h=0;h<7;++h) {
      const float fr=v->f*(h+1);
      v->ph[h]=0; v->amp[h]= fr<sr*.45 ? std::pow(br,(float)h)/(h+1) : 0;
      v->k[h]=(float)std::exp(-(1+h*.7)*(1+v->f/1500)/(in.dec*(.4+P("dec")*1.6)*sr*.5));
    }
    v->env.reset(); v->env.setParameters({.001f+P("att")*P("att"),.1f+P("dec")*3,P("sus"),.04f+P("rel")*2}); v->env.noteOn();
  }
  void noteOff(int ch, int note) {
    for (auto& v : vs) if (v.on && v.held && v.note==note && v.ch==ch) { if (pedal && ch!=16) v.ped=true; else { v.held=false; v.env.noteOff(); } }
  }
  void stopPatternNotes() { for (auto& v : vs) if (v.on && v.ch==16) { v.held=false; v.env.noteOff(); } }
  void midi(const MidiMessage& m) {
    const int ch=m.getChannel()==16 ? 1 : m.getChannel();
    if (m.isNoteOn()) noteOn(ch,m.getNoteNumber(),m.getFloatVelocity());
    else if (m.isNoteOff()) noteOff(ch,m.getNoteNumber());
    else if (m.isControllerOfType(11)) expr=m.getControllerValue()/127.f;
    else if (m.isControllerOfType(64)) { pedal=m.getControllerValue()>63;
      if (!pedal) for (auto& v : vs) if (v.ped) { v.ped=v.held=false; v.env.noteOff(); } }
    else if (m.isAllNotesOff()||m.isAllSoundOff()) { pedal=false; for (auto& v : vs) { v.held=v.ped=false; v.env.noteOff(); } }
  }
  void render(float* o, int from, int to) {
    const Inst& in=insts[(int)P("inst")]; const float tp=MathConstants<float>::twoPi, step=1/(float)sr;
    for (auto& v : vs) if (v.on) for (int i=from;i<to;++i) {
      float x=0; v.mod+=v.f*step; v.mod-=std::floor(v.mod);
      const float fm=in.fm*std::exp(-v.t*3)*std::sin(tp*v.mod);
      for (int h=0;h<7;++h) {
        if (v.amp[h]<=0) continue;
        v.ph[h]+=v.f*(h+1)*(1+.0003f*h*h+((h&1) ? in.det : -in.det))*step; v.ph[h]-=std::floor(v.ph[h]);
        x+=v.amp[h]*std::sin(tp*v.ph[h]+fm); v.amp[h]*=v.k[h];
      }
      if (v.t<.012f) x+=(rnd.nextFloat()-.5f)*in.ham*(1-v.t/.012f);
      v.t+=step; o[i]+=x*v.env.getNextSample()*v.vel*.12f;
      if (!v.env.isActive()) { v.on=false; break; }
    }
  }
  void processBlock(AudioBuffer<float>& b, MidiBuffer& mb) override {
    ScopedNoDenormals nd; const int n=b.getNumSamples(); b.clear(); if (n==0) return;
    keys.processNextMidiBuffer(mb,0,n,true);
    float* L=b.getWritePointer(0); float* R=b.getWritePointer(1);
    const bool play=playing; const int id=(int)P("pat"), var=(int)P("var");
    if ((was && !play) || lastPat!=id*3+var) stopPatternNotes();
    if (play && !was) beat=0;
    was=play; lastPat=id*3+var;
    double bpm=gens[id/6].bpm;
    if (auto* h=getPlayHead()) if (auto pos=h->getPosition()) if (auto t=pos->getBpm()) bpm=*t;
    const double bps=bpm/60/sr;
    const int count= play ? makePattern(id,var,P("swing"),P("inten"),ev) : 0;
    auto it=mb.cbegin(); int done=0;
    // bloques cortos para situar las notas del patron
    for (int a=0;a<n;a+=32) {
      const int end=jmin(a+32,n);
      for (;it!=mb.cend() && (*it).samplePosition<end;++it) { const int at=jmax(done,(*it).samplePosition); render(L,done,at); done=at; midi((*it).getMessage()); }
      if (play) {
        const double to=beat+(end-a)*bps;
        auto hit=[&](float t){ return (t>=beat && t<to) || (t+8>=beat && t+8<to); };
        for (int i=0;i<count;++i) { if (hit(ev[i].off)) noteOff(16,ev[i].note); }
        for (int i=0;i<count;++i) { if (hit(ev[i].on)) noteOn(16,ev[i].note,ev[i].vel); }
        beat= to>=8 ? to-8 : to;
      }
      render(L,done,end); done=end;
    }
    b.copyFrom(1,0,b,0,0,n);
    const float d=1+P("drive")*8;
    for (int i=0;i<n;++i) L[i]=R[i]=std::tanh(L[i]*d)/std::sqrt(d);
    const float fr[]={100,500,1000,5000,10000}; const char* ids[]={"e1","e2","e3","e4","e5"};
    for (int c=0;c<2;++c) for (int j=0;j<5;++j) {
      eq[c][j].setCoefficients(IIRCoefficients::makePeakFilter(sr,fr[j],1.f,Decibels::decibelsToGain((P(ids[j])-.5f)*24)));
      eq[c][j].processSamples(b.getWritePointer(c),n);
    }
    dsp::AudioBlock<float> blk(b);
    cho.setRate(.1f+P("crate")*4); cho.setDepth(.25f); cho.setCentreDelay(10); cho.setMix(P("cho")*.6f);
    cho.process(dsp::ProcessContextReplacing<float>(blk));
    const float ds=(float)((.05+P("dtime")*.9)*sr), fb=P("fb")*.8f, dm=P("dly");
    for (int i=0;i<n;++i) {
      const float l=dl.popSample(0,ds), r=dl.popSample(1,ds);
      dl.pushSample(0,L[i]+r*fb); dl.pushSample(1,l*fb);
      L[i]+=l*dm; R[i]+=r*dm;
    }
    Reverb::Parameters rp; rp.roomSize=P("size"); rp.damping=P("damp"); rp.wetLevel=P("rev")*.6f; rp.dryLevel=.6f; rp.width=P("width");
    verb.setParameters(rp); verb.processStereo(L,R,n);
    const float g=P("vol")*2*expr, pan=P("pan"), w=P("width")*1.6f;
    for (int i=0;i<n;++i) {
      const float m=(L[i]+R[i])*.5f, sd=(L[i]-R[i])*.5f*w;
      L[i]=std::tanh((m+sd)*g*jmin(1.f,2-2*pan)); R[i]=std::tanh((m-sd)*g*jmin(1.f,2*pan));
    }
    peakL=b.getMagnitude(0,0,n); peakR=b.getMagnitude(1,0,n);
  }
  void preset(int i) {
    auto& p=pres[i]; current=i;
    set("inst",(float)p.i); set("rev",p.rv); set("cho",p.ch); set("dly",p.dl); set("drive",p.dr);
    set("e4",.5f+p.hi/24); set("e5",.5f+p.hi/24);
  }
  int current=0;
  int getNumPrograms() override { return numElementsInArray(pres); }
  int getCurrentProgram() override { return current; }
  void setCurrentProgram(int i) override { if (isPositiveAndBelow(i,getNumPrograms()) && i!=current) preset(i); }
  const String getProgramName(int i) override { return pres[i].n; }
  void changeProgramName(int,const String&) override {}
  const String getName() const override { return "DragonMamboPiano"; }
  bool acceptsMidi() const override { return true; }
  bool producesMidi() const override { return false; }
  double getTailLengthSeconds() const override { return 6; }
  bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet()==AudioChannelSet::stereo(); }
  void getStateInformation(MemoryBlock& d) override { auto t=s.copyState(); t.setProperty("program",current,nullptr); if (auto x=t.createXml()) copyXmlToBinary(*x,d); }
  void load(const XmlElement& x) { if (x.hasTagName("DMP")) { auto t=ValueTree::fromXml(x); current=t.getProperty("program",0); s.replaceState(t); } }
  void setStateInformation(const void* d, int n) override { if (auto x=getXmlFromBinary(d,n)) load(*x); }
  bool hasEditor() const override { return true; }
  AudioProcessorEditor* createEditor() override;
};

struct Look : LookAndFeel_V4 {
  Look() { setColour(ComboBox::backgroundColourId,Colour(0xff100a02)); setColour(ComboBox::textColourId,Colour(0xffffd36a));
    setColour(TextButton::buttonColourId,Colour(0xff241703)); setColour(TextButton::textColourOffId,Colour(0xffffd36a)); }
  void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float a0,float a1,Slider&) override {
    auto r=Rectangle<int>(x,y,w,h).toFloat().reduced(3); auto c=r.getCentre(); float rad=r.getWidth()/2, a=a0+pos*(a1-a0);
    g.setColour(Colour(0xff1a1204)); g.fillEllipse(r);
    g.setColour(Colour(0xffffc43d)); g.drawEllipse(r,2.5f); g.drawLine({c,c.getPointOnCircumference(rad*.85f,a)},4);
  }
};

struct DragButton : TextButton {
  Proc& p; DragButton(Proc& pr) : TextButton("Arrastrar MIDI"), p(pr) {}
  void mouseDrag(const MouseEvent& e) override {
    if (e.getDistanceFromDragStart()<8) return;
    Ev ev[256]; const int id=(int)p.P("pat"), var=(int)p.P("var");
    const int n=makePattern(id,var,p.P("swing"),p.P("inten"),ev);
    MidiMessageSequence q; q.addEvent(MidiMessage::tempoMetaEvent(60000000/gens[id/6].bpm),0);
    for (int i=0;i<n;++i) { q.addEvent(MidiMessage::noteOn(1,ev[i].note,ev[i].vel),ev[i].on*960); q.addEvent(MidiMessage::noteOff(1,ev[i].note),ev[i].off*960); }
    q.updateMatchedPairs();
    MidiFile mf; mf.setTicksPerQuarterNote(960); mf.addTrack(q);
    auto f=File::getSpecialLocation(File::tempDirectory).getChildFile(String(gens[id/6].n)+"_"+String(id%6+1)+"_"+String::charToString("ABC"[var])+".mid");
    f.deleteFile(); { FileOutputStream o(f); if (!o.openedOk()) return; mf.writeTo(o); }
    DragAndDropContainer::performExternalDragDropOfFiles({f.getFullPathName()},false,this);
  }
};

class Editor : public AudioProcessorEditor, Timer {
  Proc& p; Look look; Image art; Component canvas, fx;
  OwnedArray<Slider> sl; OwnedArray<Label> lb; OwnedArray<AudioProcessorValueTreeState::SliderAttachment> sa;
  ComboBox inst, pat, var, pre; OwnedArray<AudioProcessorValueTreeState::ComboBoxAttachment> ca;
  TextButton play, stop, gear, info, piano, note, save{"Guardar"}, open{"Cargar"}, prev{"<"}, next{">"};
  DragButton drag; MidiKeyboardComponent kb; std::unique_ptr<FileChooser> fc;
  void knob(Component& parent, int i, Rectangle<int> r, bool label) {
    auto* k=sl.add(new Slider(Slider::RotaryHorizontalVerticalDrag,Slider::NoTextBox));
    k->setBounds(r); k->setTooltip(ks[i].n); k->setPopupDisplayEnabled(true,false,this); parent.addAndMakeVisible(k);
    sa.add(new AudioProcessorValueTreeState::SliderAttachment(p.s,ks[i].id,*k));
    if (label) { auto* l=lb.add(new Label({},ks[i].n)); l->setJustificationType(Justification::centred); l->setBounds(r.getX()-25,r.getBottom(),r.getWidth()+50,22); parent.addAndMakeVisible(l); }
  }
  void hot(TextButton& b, Rectangle<int> r, const String& tip) { b.setBounds(r); b.setTooltip(tip); b.setAlpha(0.01f); canvas.addAndMakeVisible(b); }
  void combo(ComboBox& c, const char* id, Rectangle<int> r) {
    c.addItemList(p.s.getParameter(id)->getAllValueStrings(),1); c.setBounds(r); canvas.addAndMakeVisible(c);
    ca.add(new AudioProcessorValueTreeState::ComboBoxAttachment(p.s,id,c));
  }
  void file(bool saving) {
    fc=std::make_unique<FileChooser>(saving?"Guardar preset":"Cargar preset",File::getSpecialLocation(File::userDocumentsDirectory),"*.dmpreset");
    fc->launchAsync((saving?FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting:FileBrowserComponent::openMode)|FileBrowserComponent::canSelectFiles,
      [this,saving](const FileChooser& c){ auto f=c.getResult(); if (f==File()) return;
        if (saving) { if (auto x=p.s.copyState().createXml()) x->writeTo(f.withFileExtension("dmpreset")); }
        else if (auto x=parseXML(f)) p.load(*x); });
  }
  TooltipWindow tips{this};
public:
  Editor(Proc& pr) : AudioProcessorEditor(pr), p(pr), drag(pr), kb(pr.keys,MidiKeyboardComponent::horizontalKeyboard) {
    art=ImageCache::getFromMemory(BinaryData::ui_png,BinaryData::ui_pngSize); setLookAndFeel(&look);
    addAndMakeVisible(canvas); canvas.setBounds(0,0,1536,1024);
    hot(play,{978,68,130,74},"Reproducir"); hot(stop,{1134,68,140,74},"Detener"); hot(gear,{1300,66,82,78},"Efectos y mezcla");
    hot(info,{1406,66,82,78},"Informacion"); hot(piano,{632,250,162,80},"Instrumentos"); hot(note,{818,250,136,80},"Patrones");
    play.onClick=[this]{ p.playing=true; }; stop.onClick=[this]{ p.playing=false; };
    piano.onClick=[this]{ inst.showPopup(); }; note.onClick=[this]{ pat.showPopup(); };
    info.onClick=[this]{ AlertWindow::showMessageBoxAsync(MessageBoxIconType::InfoIcon,"Dragon Mambo Piano PRO","Dragon Audio Instruments. Sonido sintetizado.","OK",this); };
    combo(inst,"inst",{1006,248,486,40}); combo(pat,"pat",{1006,294,486,40});
    knob(canvas,0,{1417,377,52,52},false); knob(canvas,1,{1417,449,52,52},false); knob(canvas,3,{1417,522,52,52},false); knob(canvas,4,{1442,690,56,56},false);
    for (int i=0;i<p.getNumPrograms();++i) pre.addItem(pres[i].n,i+1);
    pre.setSelectedId(p.current+1,dontSendNotification); pre.onChange=[this]{ p.setCurrentProgram(pre.getSelectedId()-1); };
    prev.onClick=[this]{ pre.setSelectedId((p.current+29)%30+1); }; next.onClick=[this]{ pre.setSelectedId((p.current+1)%30+1); };
    save.onClick=[this]{ file(true); }; open.onClick=[this]{ file(false); };
    prev.setBounds(40,782,34,34); pre.setBounds(78,782,250,34); next.setBounds(332,782,34,34);
    save.setBounds(372,782,90,34); open.setBounds(466,782,90,34); drag.setBounds(724,782,140,34);
    for (Component* c : std::initializer_list<Component*>{&prev,&pre,&next,&save,&open,&drag}) canvas.addAndMakeVisible(c);
    combo(var,"var",{562,782,156,34});
    kb.setBounds(50,852,1436,136); kb.setAvailableRange(36,96); kb.setKeyWidth(1436/36.f); canvas.addAndMakeVisible(kb);
    // panel de efectos (boton de engranaje)
    canvas.addChildComponent(fx); fx.setBounds(30,210,930,565);
    int c=0; for (int i=2;i<(int)numElementsInArray(ks);++i) { if (i==3||i==4) continue; knob(fx,i,{40+(c%6)*150,15+(c/6)*135,80,80},true); ++c; }
    gear.onClick=[this]{ fx.setVisible(!fx.isVisible()); repaint(); };
    canvas.setTransform(AffineTransform::scale(.7f)); setSize(1075,717); startTimerHz(20);
  }
  ~Editor() override { setLookAndFeel(nullptr); }
  void timerCallback() override { repaint(); }
  void paint(Graphics& g) override {
    g.drawImage(art,getLocalBounds().toFloat()); g.addTransform(AffineTransform::scale(.7f));
    if (fx.isVisible()) { g.setColour(Colour(0xee0c0802)); g.fillRoundedRectangle(30,210,930,565,14); }
    // envolvente real
    g.setColour(Colour(0xff120c02)); g.fillRect(1010,382,368,188);
    const float a=1010+10+p.P("att")*80, d=a+30+p.P("dec")*120, sy=560-p.P("sus")*165, r=d+60+p.P("rel")*60;
    Path e; e.startNewSubPath(1015,562); e.lineTo(a,395); e.lineTo(d,sy); e.lineTo(d+50,sy); e.lineTo(r,562);
    g.setColour(Colour(0xffffc43d)); g.strokePath(e,PathStrokeType(4));
    g.fillRect(975.f,590.f,490*jmin(1.f,p.peakL.load()),5.f); g.fillRect(975.f,598.f,490*jmin(1.f,p.peakR.load()),5.f);
  }
};
AudioProcessorEditor* Proc::createEditor() { return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
