#include "PluginEditor.h"
using namespace juce;
namespace {
const Colour red=Colour::fromRGB(211,45,48), steel=Colour::fromRGB(188,194,198), muted=Colour::fromRGB(135,143,149);
const Colour background=Colour::fromRGB(15,17,20), panel=Colour::fromRGB(29,33,37), line=Colour::fromRGB(67,71,76);
const char* bandNames[]={"HPF","LOW","LOW MID","HIGH MID","HIGH","LPF"};
const char* bandTypes[]={"12 dB/OCT","LOW SHELF","BELL","BELL","HIGH SHELF","12 dB/OCT"};
void labelStyle(Label& l,const String& text,float size=12){l.setText(text,dontSendNotification);l.setFont(Font(size,Font::bold));l.setColour(Label::textColourId,muted);l.setJustificationType(Justification::centred);}
}
MetalEQEditor::HardwareLook::HardwareLook(){
    setColour(Slider::textBoxTextColourId,steel);
    setColour(Slider::textBoxBackgroundColourId,Colour(0xff101216));
    setColour(Slider::textBoxOutlineColourId,line);
    setColour(ComboBox::backgroundColourId,Colour(0xff111317));setColour(ComboBox::outlineColourId,line);
    setColour(ComboBox::textColourId,steel);setColour(ComboBox::arrowColourId,red);
    setColour(PopupMenu::backgroundColourId,panel);setColour(PopupMenu::textColourId,steel);setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xff572528));
    setColour(TextButton::buttonColourId,Colour(0xff262a2e));setColour(TextButton::buttonOnColourId,Colour(0xff8c252b));
    setColour(TextButton::textColourOffId,steel);setColour(TextButton::textColourOnId,Colours::white);
}
void MetalEQEditor::HardwareLook::drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float start,float end,Slider&){
    auto centre=Rectangle<float>((float)x,(float)y,(float)w,(float)h).getCentre();
    float r=std::min(w,h)*.38f, angle=start+(end-start)*pos;
    Path track;track.addCentredArc(centre.x,centre.y,r+5,r+5,0,start,end,true);
    g.setColour(Colour(0xff090b0d));g.strokePath(track,PathStrokeType(4.0f,PathStrokeType::curved,PathStrokeType::rounded));
    Path arc;arc.addCentredArc(centre.x,centre.y,r+5,r+5,0,start,angle,true);g.setColour(red);g.strokePath(arc,PathStrokeType(3.2f,PathStrokeType::curved,PathStrokeType::rounded));
    auto circle=Rectangle<float>(r*2,r*2).withCentre(centre);
    g.setColour(Colours::black.withAlpha(.7f));g.fillEllipse(circle.translated(0,3).expanded(1));
    g.setGradientFill(ColourGradient(Colour(0xffaeb6bc),circle.getX(),circle.getY(),Colour(0xff343b41),circle.getRight(),circle.getBottom(),false));g.fillEllipse(circle);
    g.setColour(Colour(0xff121416));g.drawEllipse(circle,1.5f);
    auto cap=circle.reduced(4);g.setGradientFill(ColourGradient(Colour(0xff68737c),cap.getCentreX(),cap.getY(),Colour(0xff272c30),cap.getCentreX(),cap.getBottom(),false));g.fillEllipse(cap);
    g.setColour(Colour(0xffeceff0));g.drawLine(centre.x+std::sin(angle)*(r*.38f),centre.y-std::cos(angle)*(r*.38f),centre.x+std::sin(angle)*(r*.80f),centre.y-std::cos(angle)*(r*.80f),2.2f);
}
MetalEQEditor::Plot::Plot(MetalEQProcessor& proc):p(proc){smooth.fill(-90);}
Rectangle<float> MetalEQEditor::Plot::chart() const {return getLocalBounds().toFloat().reduced(46,28);}
float MetalEQEditor::Plot::xAt(double f,Rectangle<float> r) const {return r.getX()+r.getWidth()*(float)(std::log(std::clamp(f,20.0,20000.0)/20.0)/std::log(1000.));}
float MetalEQEditor::Plot::yAt(double db,Rectangle<float> r) const {return r.getCentreY()-(float)db*r.getHeight()/36.f;}
void MetalEQEditor::Plot::tick(){
    std::array<float,4096> buf;int n=p.pullSpectrum(buf.data(),(int)buf.size());
    if(n>0){
        for(int i=0;i<n;++i){ring[(size_t)ringPos]=buf[(size_t)i];ringPos=(ringPos+1)%size;}
        data.fill(0);for(int i=0;i<size;++i)data[(size_t)i]=ring[(size_t)((ringPos+i)%size)];
        window.multiplyWithWindowingTable(data.data(),size);fft.performFrequencyOnlyForwardTransform(data.data(),true);
        for(int i=0;i<size/2;++i){float v=std::clamp(20.f*std::log10(std::max(1e-8f,data[(size_t)i]/(size*.25f))),-90.f,0.f);smooth[(size_t)i]=.74f*smooth[(size_t)i]+.26f*v;}
    }else for(auto& v:smooth)v=std::max(-90.f,v-1.0f);
    repaint();
}
void MetalEQEditor::Plot::paint(Graphics& g){
    g.setColour(Colour(0xff0b0d10));g.fillRoundedRectangle(getLocalBounds().toFloat(),6);
    g.setColour(line);g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f),6,1);
    auto r=chart();g.setFont(10);
    const double freqs[]={20,50,100,200,500,1000,2000,5000,10000,20000};
    for(double f:freqs){float x=xAt(f,r);g.setColour(Colour(0xff272d32));g.drawVerticalLine((int)x,r.getY(),r.getBottom());g.setColour(muted);
      g.drawText(f>=1000?String(f/1000,0)+"k":String(f,0),(int)x-18,(int)r.getBottom()+5,36,13,Justification::centred);}
    for(int d=-18;d<=18;d+=6){float y=yAt(d,r);g.setColour(d==0?Colour(0xff62676b):Colour(0xff272d32));g.drawHorizontalLine((int)y,r.getX(),r.getRight());g.setColour(muted);g.drawText(String(d),0,(int)y-7,38,14,Justification::centredRight);}
    auto s=p.settings();auto sr=p.runningRate.load();const int bankIndex=s.mode==atranium::Mode::Linked?0:bank;
    Path spectrumPath,curve; int width=(int)r.getWidth();
    for(int i=0;i<=width;++i){
        double f=20*std::pow(1000.,(double)i/std::max(1,width));int bin=std::clamp((int)std::round(f/sr*size),0,size/2-1);
        float xx=r.getX()+i,yy=r.getBottom()-(smooth[(size_t)bin]+90.f)*r.getHeight()/90.f;
        auto db=s.bypass?0.0:atranium::responseDb(s.shape[(size_t)bankIndex],std::min(f,sr*.475),sr,s.intensity);
        float y=std::clamp(yAt(db,r),r.getY(),r.getBottom());
        if(i==0){spectrumPath.startNewSubPath(xx,yy);curve.startNewSubPath(xx,y);}else{spectrumPath.lineTo(xx,yy);curve.lineTo(xx,y);}
    }
    auto fill=spectrumPath;fill.lineTo(r.getRight(),r.getBottom());fill.lineTo(r.getX(),r.getBottom());fill.closeSubPath();
    g.setColour(Colour(0xff60737f).withAlpha(.16f));g.fillPath(fill);g.setColour(Colour(0xff849aa5).withAlpha(.7f));g.strokePath(spectrumPath,PathStrokeType(1.0f));
    g.setColour(red.withAlpha(.15f));g.strokePath(curve,PathStrokeType(7));g.setColour(red);g.strokePath(curve,PathStrokeType(2.1f));
    for(int k=0;k<6;++k){auto v=s.shape[(size_t)bankIndex].bands[(size_t)k];float x=xAt(v.hz,r),y=yAt(k==0||k==5?0:v.db,r);g.setColour(v.enabled?steel:line);g.fillEllipse(x-4,y-4,8,8);g.setColour(background);g.drawEllipse(x-4,y-4,8,8,1);}
    g.setColour(muted);g.drawText("EQ dB",8,5,64,16,Justification::left);g.drawText("INPUT SPECTRUM  -90 to 0 dBFS",getWidth()-230,5,220,16,Justification::right);
}
void MetalEQEditor::Plot::mouseDown(const MouseEvent& e){
    auto r=chart();auto s=p.settings();auto& q=s.shape[s.mode==atranium::Mode::Linked?0:(size_t)bank];float best=14;drag=-1;
    for(int k=0;k<6;++k){auto band=q.bands[(size_t)k];Point<float> pt{xAt(band.hz,r),yAt(k==0||k==5?0:band.db,r)};float dist=e.position.getDistanceFrom(pt);if(dist<best){best=dist;drag=k;}}
    if(drag>=0)mouseDrag(e);
}
void MetalEQEditor::Plot::mouseDrag(const MouseEvent& e){
    if(drag<0)return;auto r=chart();auto s=p.settings();int edit=s.mode==atranium::Mode::Linked?0:bank;
    float t=std::clamp((e.position.x-r.getX())/r.getWidth(),0.f,1.f),hz=20.f*std::pow(1000.f,t);
    p.setValue(MetalEQProcessor::bandID(edit,drag,"freq"),hz);
    if(drag!=0&&drag!=5)p.setValue(MetalEQProcessor::bandID(edit,drag,"gain"),std::clamp((r.getCentreY()-e.position.y)*36.f/r.getHeight(),-18.f,18.f));
}
MetalEQEditor::MetalEQEditor(MetalEQProcessor& proc):AudioProcessorEditor(&proc),p(proc),plot(proc){
    setLookAndFeel(&look);
    setSize(1120,710);setResizable(true,true);setResizeLimits(1000,650,1600,940);
    for(auto* c:std::initializer_list<Component*>{&category,&preset,&mode,&bank,&prev,&next,&save,&load,&a,&b,&bypass,&autoGain,&smart,&plot,&status})addAndMakeVisible(*c);
    for(auto& entry:atranium::factoryPresets())categories.addIfNotAlreadyThere(String(entry.category));
    category.addItem("Select instrument",1);for(int i=0;i<categories.size();++i)category.addItem(categories[i],i+2);
    category.setSelectedId(1,dontSendNotification);
    mode.addItemList({"Linked","Left / Right","Mid / Side"},1);
    bank.addItemList({"A / Left / Mid","B / Right / Side"},1);bank.setSelectedId(1,dontSendNotification);
    modeAtt=std::make_unique<ComboAttachment>(p.params,"mode",mode);
    for(auto* button:{&bypass,&autoGain})button->setClickingTogglesState(true);
    bypassAtt=std::make_unique<ButtonAttachment>(p.params,"bypass",bypass);
    autoAtt=std::make_unique<ButtonAttachment>(p.params,"autoGain",autoGain);
    Slider* controls[]={&input,&output,&intensity,&smartAmount};
    const char* ids[]={"input","output","intensity","smartAmount"};
    const char* names[]={"INPUT","OUTPUT","INTENSITY","SMART STRENGTH"};
    for(int i=0;i<4;++i){configSlider(*controls[i],i<2?" dB":" %");addAndMakeVisible(*controls[i]);labelStyle(globals[i],names[i]);addAndMakeVisible(globals[i]);globalAtt[i]=std::make_unique<SliderAttachment>(p.params,ids[i],*controls[i]);}
    for(int k=0;k<6;++k){auto& bb=bands[k];labelStyle(bb.name,bandNames[k],14);bb.name.setColour(Label::textColourId,steel);
        addAndMakeVisible(bb.name);bb.active.setClickingTogglesState(true);addAndMakeVisible(bb.active);
        configSlider(bb.freq," Hz");configSlider(bb.gain," dB");configSlider(bb.q,"");
        addAndMakeVisible(bb.freq);addAndMakeVisible(bb.gain);addAndMakeVisible(bb.q);
        const char* names2[]={"FREQ","GAIN","Q"};for(int i=0;i<3;++i){labelStyle(bb.labels[i],names2[i],10);addAndMakeVisible(bb.labels[i]);}
        bool cutoff=k==0||k==5,shelf=k==1||k==4;bb.gain.setEnabled(!cutoff);bb.q.setEnabled(!shelf);
    }
    category.onChange=[this]{populatePresets();};
    preset.onChange=[this]{if(preset.getSelectedId()>0)p.loadPreset(preset.getSelectedId()-1);};
    prev.onClick=[this]{int index=preset.getSelectedItemIndex();if(!filtered.empty())preset.setSelectedItemIndex((index<=0?(int)filtered.size()-1:index-1),sendNotificationSync);};
    next.onClick=[this]{int index=preset.getSelectedItemIndex();if(!filtered.empty())preset.setSelectedItemIndex((index+1)%(int)filtered.size(),sendNotificationSync);};
    mode.onChange=[this]{if(mode.getSelectedId()==1){bank.setSelectedId(1,dontSendNotification);currentBank=0;}bank.setEnabled(mode.getSelectedId()!=1);rebind();};
    bank.onChange=[this]{currentBank=std::max(0,bank.getSelectedId()-1);rebind();};
    a.onClick=[this]{compareTo(0);};b.onClick=[this]{compareTo(1);};
    a.setToggleState(true,dontSendNotification);p.saveCompare(0);
    save.onClick=[this]{fileDialog(true);};load.onClick=[this]{fileDialog(false);};
    smart.onClick=[this]{p.requestSmart(currentBank);status.setText("Play the selected track for 3 seconds.",dontSendNotification);};
    labelStyle(status,"Ready  |  Select an instrument preset",12);status.setJustificationType(Justification::centredLeft);
    bank.setEnabled(mode.getSelectedId()!=1);rebind();syncPreset();startTimerHz(25);
}
MetalEQEditor::~MetalEQEditor(){stopTimer();setLookAndFeel(nullptr);}
void MetalEQEditor::configSlider(Slider& s,const String& suffix){s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(Slider::TextBoxBelow,false,72,20);s.setTextValueSuffix(suffix);s.setRotaryParameters(MathConstants<float>::pi*1.22f,MathConstants<float>::pi*2.78f,true);}
void MetalEQEditor::rebind(){
    int e=mode.getSelectedId()==1?0:currentBank;
    for(int k=0;k<6;++k){auto& v=bands[k];v.onAtt.reset();v.fAtt.reset();v.gAtt.reset();v.qAtt.reset();
        auto id=[&](const char* name){return MetalEQProcessor::bandID(e,k,name);};
        v.onAtt=std::make_unique<ButtonAttachment>(p.params,id("on"),v.active);
        v.fAtt=std::make_unique<SliderAttachment>(p.params,id("freq"),v.freq);
        v.gAtt=std::make_unique<SliderAttachment>(p.params,id("gain"),v.gain);
        v.qAtt=std::make_unique<SliderAttachment>(p.params,id("q"),v.q);
    }plot.setBank(e);
}
void MetalEQEditor::populatePresets(int current){
    preset.clear(dontSendNotification);filtered.clear();auto cat=category.getText();auto& all=atranium::factoryPresets();
    for(int i=0;i<(int)all.size();++i)if(cat==String(all[(size_t)i].category)){preset.addItem(String(all[(size_t)i].name),i+1);filtered.push_back(i);}
    if(current>=0)preset.setSelectedId(current+1,dontSendNotification);
    else if(!filtered.empty())preset.setSelectedItemIndex(0,sendNotificationSync);
    else preset.setTextWhenNothingSelected("Choose instrument first");
}
void MetalEQEditor::syncPreset(){
    int i=p.presetIndex();lastPreset=i;
    if(i>=0&&i<(int)atranium::factoryPresets().size()){
        auto& x=atranium::factoryPresets()[(size_t)i];category.setSelectedId(categories.indexOf(String(x.category))+2,dontSendNotification);populatePresets(i);
    }else{category.setSelectedId(1,dontSendNotification);preset.clear(dontSendNotification);filtered.clear();preset.setTextWhenNothingSelected("Custom / Flat");}
}
void MetalEQEditor::compareTo(int slot){
    if(slot==activeCompare)return;p.saveCompare(activeCompare);
    if(p.hasCompare(slot))p.recallCompare(slot);else p.saveCompare(slot);
    activeCompare=slot;a.setToggleState(slot==0,dontSendNotification);b.setToggleState(slot==1,dontSendNotification);syncPreset();
}
void MetalEQEditor::fileDialog(bool writing){
    auto dir=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Atranium").getChildFile("Metal EQ Pro").getChildFile("Presets");
    if(!dir.createDirectory()){status.setText("Cannot create preset folder.",dontSendNotification);return;}
    chooser=std::make_unique<FileChooser>(writing?"Save Atranium preset":"Load Atranium preset",dir,"*.atreq");
    auto flags=FileBrowserComponent::canSelectFiles|(writing?(FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting):FileBrowserComponent::openMode);
    chooser->launchAsync(flags,[safe=Component::SafePointer<MetalEQEditor>(this),writing](const FileChooser& fc){
        if(safe==nullptr)return;auto f=fc.getResult();if(f==File())return;
        if(writing){f=f.withFileExtension(".atreq");auto xml=safe->p.params.copyState().createXml();bool ok=xml&&xml->writeTo(f);safe->status.setText(ok?"Saved: "+f.getFileName():"Save failed.",dontSendNotification);}
        else{auto xml=XmlDocument::parse(f);if(xml){auto tree=ValueTree::fromXml(*xml);if(tree.hasType(safe->p.params.state.getType())){safe->p.restoreTree(tree);safe->syncPreset();safe->status.setText("Loaded: "+f.getFileName(),dontSendNotification);return;}}safe->status.setText("Invalid Atranium preset file.",dontSendNotification);}
    });
}
void MetalEQEditor::timerCallback(){
    plot.tick();for(int i=0;i<2;++i){inMeters[i]=std::max(inMeters[i]*.85f,p.inPeak[i].exchange(0));outMeters[i]=std::max(outMeters[i]*.85f,p.outPeak[i].exchange(0));}
    if(lastPreset!=p.presetIndex())syncPreset();
    int state=p.smartState.load();
    if(state==2)status.setText("Smart EQ analysis  "+String((int)(100*p.smartProgress.load()))+"%  |  Keep playing",dontSendNotification);
    else if(state==3){if(p.applySmart())status.setText("Smart EQ applied bounded corrections. Compare by ear.",dontSendNotification);}
    else if(state==4){status.setText("Signal too quiet. Play audio and analyse again.",dontSendNotification);p.clearSmart();}
    smart.setEnabled(state!=1&&state!=2);repaint();
}
void MetalEQEditor::meter(Graphics& g,Rectangle<int> r,const std::array<float,2>& values,const String& title){
    g.setColour(muted);g.setFont(Font(11,Font::bold));g.drawText(title,r.removeFromTop(17),Justification::centred);
    for(int k=0;k<2;++k){auto lane=r.removeFromTop(12).reduced(0,2);g.setColour(Colour(0xff090b0d));g.fillRoundedRectangle(lane.toFloat(),2);
        double db=std::clamp(atranium::gainToDb(values[k]),-60.,6.);auto level=lane.withWidth((int)(lane.getWidth()*(db+60)/66));
        g.setGradientFill(ColourGradient(Colour(0xff547d74),lane.getX(),0,db>=0?red:Colour(0xffc5a563),lane.getRight(),0,false));g.fillRoundedRectangle(level.toFloat(),2);}
}
void MetalEQEditor::paint(Graphics& g){
    g.fillAll(background);g.setGradientFill(ColourGradient(Colour(0xff343a40),0,0,Colour(0xff141619),0,92,false));g.fillRect(0,0,getWidth(),90);
    for(int y=0;y<90;y+=3){g.setColour(Colours::white.withAlpha(.018f));g.drawHorizontalLine(y,0,(float)getWidth());}
    g.setColour(red);g.fillRect(0,89,getWidth(),2);
    g.setColour(steel);g.setFont(Font(24,Font::bold));g.drawText("ATRANIUM",20,7,235,32,Justification::left);
    g.setColour(red);g.setFont(Font(14,Font::bold));g.drawText("METAL EQ PRO",22,38,220,20,Justification::left);
    g.setFont(10);g.setColour(muted);g.drawText(String(p.getTotalNumInputChannels()==1?"MONO IN / OUT":"STEREO IN / OUT")+"   |   V0.1",22,60,270,20,Justification::left);
    auto bandTop=plot.getBottom()+12;auto w=(getWidth()-36)/6;
    for(int k=0;k<6;++k){auto rect=Rectangle<float>(18.f+k*w,(float)bandTop,(float)w-6, (float)(getHeight()-bandTop-125));
       g.setGradientFill(ColourGradient(Colour(0xff343b42),rect.getX(),rect.getY(),panel,rect.getRight(),rect.getBottom(),false));g.fillRoundedRectangle(rect,5);
       g.setColour(line);g.drawRoundedRectangle(rect,5,1);g.setColour(muted);g.setFont(9);g.drawText(bandTypes[k],rect.getX(),rect.getY()+25,rect.getWidth(),14,Justification::centred);}
    auto bottom=Rectangle<int>(18,getHeight()-112,getWidth()-36,92);
    g.setColour(panel);g.fillRoundedRectangle(bottom.toFloat(),5);g.setColour(line);g.drawRoundedRectangle(bottom.toFloat(),5,1);
    meter(g,{24,getHeight()-98,110,48},inMeters,"INPUT");
    meter(g,{getWidth()-134,getHeight()-98,110,48},outMeters,"OUTPUT");
}
void MetalEQEditor::resized(){
    int W=getWidth(),H=getHeight();int x=264;category.setBounds(x,14,156,28);x+=162;preset.setBounds(x,14,206,28);x+=212;prev.setBounds(x,14,31,28);next.setBounds(x+34,14,31,28);x+=70;save.setBounds(x,14,56,28);load.setBounds(x+60,14,56,28);
    a.setBounds(W-86,14,31,28);b.setBounds(W-50,14,31,28);
    mode.setBounds(264,49,160,28);bank.setBounds(430,49,170,28);bypass.setBounds(W-216,49,90,28);autoGain.setBounds(W-120,49,100,28);
    plot.setBounds(18,104,W-36,(int)(H*.37));
    int bandTop=plot.getBottom()+12, w=(W-36)/6, bandBottom=H-125;
    for(int i=0;i<6;++i){auto& z=bands[i];int bx=18+i*w;z.name.setBounds(bx,bandTop+5,w-6,20);z.active.setBounds(bx+(w-6)/2-24,bandTop+43,48,21);
        int area=bandBottom-(bandTop+71);int knobH=std::max(55,area/2);
        z.freq.setBounds(bx+6,bandTop+66,w-18,knobH-12);z.labels[0].setBounds(bx,bandTop+66+knobH-11,w-6,12);
        int half=(w-10)/2;z.gain.setBounds(bx+1,bandTop+66+knobH,half,knobH-14);z.q.setBounds(bx+half+2,bandTop+66+knobH,half,knobH-14);
        z.labels[1].setBounds(bx,bandTop+66+knobH*2-12,half,12);z.labels[2].setBounds(bx+half+2,bandTop+66+knobH*2-12,half,12);}
    int top=H-108;int bx=142;int available=W-290;int block=available/5;
    Slider* s[]={&input,&output,&intensity,&smartAmount};
    for(int i=0;i<4;++i){s[i]->setBounds(bx+block*i,top,block,72);globals[i].setBounds(bx+block*i,top+70,block,17);}
    smart.setBounds(bx+block*4+4,top+21,block-8,35);status.setBounds(20,H-20,W-40,16);
}
