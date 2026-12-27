#include "UI.hpp"
#include "Settings.hpp"
#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <functional>
#include <iomanip>
#include <sstream>
using namespace geode::prelude;
namespace {
class Overlay : public CCNode {
public:
    CCLabelBMFont *counter = nullptr, *hz = nullptr, *ms = nullptr;
    float age = 1;
    static Overlay* create() {
        auto p = new Overlay;
        if (!p->init()) { delete p; return nullptr; }
        p->autorelease();
        auto size = CCDirector::sharedDirector()->getWinSize();
        p->counter = CCLabelBMFont::create("", "bigFont.fnt");
        p->counter->setAnchorPoint({1,1});
        p->counter->setPosition({size.width-12,size.height-45});
        p->addChild(p->counter);
        p->hz = CCLabelBMFont::create("", "bigFont.fnt");
        p->ms = CCLabelBMFont::create("", "bigFont.fnt");
        p->hz->setAnchorPoint({1,0}); p->ms->setAnchorPoint({1,0});
        p->hz->setPosition({size.width-12,32});
        p->ms->setPosition({size.width-12,13});
        p->hz->setScale(.48f); p->ms->setScale(.48f);
        p->addChild(p->hz); p->addChild(p->ms);
        p->hz->setVisible(false); p->ms->setVisible(false);
        p->scheduleUpdate(); return p;
    }
    void update(float dt) override {
        age = std::min(1.f, age + std::max(0.f,dt));
        bool visible = preferences().info && age < .8f;
        hz->setVisible(visible); ms->setVisible(visible);
        auto opacity = static_cast<GLubyte>(255 * std::clamp((.8f-age)/.5f,0.f,1.f));
        hz->setOpacity(opacity); ms->setOpacity(opacity);
    }
    void refresh() {
        auto const& p = preferences();
        counter->setVisible(p.counter);
        std::string text;
        auto const& counts = sessionCounter().counts;
        for (std::size_t i=0;i<p.ranges.size();++i) if (p.ranges[i].enabled) {
            if (!text.empty()) text += "\n";
            text += rangeName(p.ranges[i]) + ": " + std::to_string(i<counts.size()?counts[i]:0);
        }
        counter->setString(text.c_str());
        auto size = CCDirector::sharedDirector()->getWinSize();
        auto content = counter->getContentSize();
        float scale = .42f;
        if (content.width > 0) scale = std::min(scale,(size.width*.35f)/content.width);
        if (content.height > 0) scale = std::min(scale,(size.height-100)/content.height);
        counter->setScale(std::max(.01f,scale));
        if (!p.info) { hz->setVisible(false); ms->setVisible(false); age=1; }
    }
    void show(timing::Window w) {
        auto f = timing::minimumHz(w);
        if (!f || !preferences().info) return;
        auto a = std::to_string(*f) + " Hz";
        std::ostringstream b; b << std::fixed << std::setprecision(2) << (w.end-w.start)*1000 << " ms";
        hz->setString(a.c_str()); ms->setString(b.str().c_str());
        age=0; hz->setOpacity(255); ms->setOpacity(255);
        hz->setVisible(true); ms->setVisible(true);
    }
};
CCMenuItemSpriteExtra* button(char const* title, CCObject* target, SEL_MenuHandler selector,
                             CCMenu* menu, float x, float y, int tag, float scale=.42f) {
    auto label = CCLabelBMFont::create(title,"bigFont.fnt");
    label->setScale(scale);
    auto item = CCMenuItemSpriteExtra::create(label,target,selector);
    item->setPosition({x,y}); item->setTag(tag); menu->addChild(item); return item;
}
CCLabelBMFont* label(CCNode* parent, char const* text, float x, float y, float scale) {
    auto l=CCLabelBMFont::create(text,"bigFont.fnt");
    l->setPosition({x,y}); l->setScale(scale); parent->addChild(l); return l;
}
bool parseNumber(std::string const& s, std::uint64_t& n) {
    auto r=std::from_chars(s.data(),s.data()+s.size(),n);
    return r.ec == std::errc{} && r.ptr == s.data()+s.size() && n <= (1ULL<<52);
}
class RangeEditor : public Popup {
    TextInput *low=nullptr,*high=nullptr;
    std::function<void(Range,bool)> done;
    bool enabled=true;
    bool setup(Range r, bool existing, std::function<void(Range,bool)> cb) {
        if (!Popup::init(300,190)) return false;
        done=std::move(cb); enabled=r.enabled;
        setTitle(existing?"Edit range":"Add range");
        low=TextInput::create(110,"Min"); high=TextInput::create(110,"Max");
        low->setCommonFilter(CommonFilter::Uint); high->setCommonFilter(CommonFilter::Uint);
        low->setString(std::to_string(r.min)); high->setString(std::to_string(r.max));
        low->setPosition({85,105}); high->setPosition({215,105});
        m_mainLayer->addChild(low); m_mainLayer->addChild(high);
        auto menu=CCMenu::create(); menu->setPosition({0,0}); m_mainLayer->addChild(menu);
        button("Apply",this,menu_selector(RangeEditor::apply),menu,150,37,0);
        if (existing) button("Delete",this,menu_selector(RangeEditor::remove),menu,150,67,0,.35f);
        return true;
    }
    void apply(CCObject*) {
        Range r{0,0,enabled};
        if (!parseNumber(low->getString(),r.min) || !parseNumber(high->getString(),r.max) || r.min>r.max) {
            FLAlertLayer::create("Invalid range","Enter nonnegative integers with min <= max.","OK")->show(); return;
        }
        done(r,false); onClose(nullptr);
    }
    void remove(CCObject*) { done({},true); onClose(nullptr); }
public:
    static RangeEditor* create(Range r, bool existing, std::function<void(Range,bool)> cb) {
        auto p=new RangeEditor;
        if (p->setup(r,existing,std::move(cb))) { p->autorelease(); return p; }
        delete p; return nullptr;
    }
};
class SettingsWindow : public Popup {
    Preferences draft;
    TextInput* tps=nullptr;
    ScrollLayer* list=nullptr;
    CCMenuItemSpriteExtra *counterBtn=nullptr,*infoBtn=nullptr;
    bool setup() {
        if (!Popup::init(360,285)) return false;
        draft=preferences(); setTitle("Timing settings");
        label(m_mainLayer,"TPS",45,230,.45f);
        tps=TextInput::create(135,"TPS");
        tps->setFilter("0123456789.");
        std::ostringstream v; v << std::setprecision(15) << draft.tps;
        tps->setString(v.str()); tps->setPosition({150,230}); m_mainLayer->addChild(tps);
        auto menu=CCMenu::create(); menu->setPosition({0,0}); m_mainLayer->addChild(menu);
        counterBtn=button(draft.counter?"Counter ON":"Counter OFF",this,menu_selector(SettingsWindow::toggle),menu,65,194,0,.34f);
        infoBtn=button(draft.info?"Info ON":"Info OFF",this,menu_selector(SettingsWindow::toggle),menu,245,194,1,.34f);
        button("Add",this,menu_selector(SettingsWindow::add),menu,55,22,0,.38f);
        button("Save",this,menu_selector(SettingsWindow::save),menu,305,22,0,.38f);
        list=ScrollLayer::create(CCSize{320,136});
        list->setPosition({20,43}); m_mainLayer->addChild(list);
        drawRows(); return true;
    }
    void drawRows() {
        list->m_contentLayer->removeAllChildrenWithCleanup(true);
        float height=std::max(136.f,static_cast<float>(draft.ranges.size())*25);
        list->m_contentLayer->setContentSize({320,height});
        for (std::size_t i=0;i<draft.ranges.size();++i) {
            float y=height-13-static_cast<float>(i)*25;
            auto r=draft.ranges[i];
            auto l=label(list->m_contentLayer,rangeName(r).c_str(),8,y,.36f);
            l->setAnchorPoint({0,.5f});
            auto row=CCMenu::create();
            row->ignoreAnchorPointForPosition(false);
            row->setAnchorPoint({0,.5f}); row->setContentSize({320,25});
            row->setPosition({0,y}); list->m_contentLayer->addChild(row);
            button("Edit",this,menu_selector(SettingsWindow::edit),row,255,12.5f,static_cast<int>(i),.32f);
            button(r.enabled?"ON":"OFF",this,menu_selector(SettingsWindow::enable),row,195,12.5f,static_cast<int>(i),.32f);
        }
    }
    void toggle(CCObject* sender) {
        auto item=static_cast<CCMenuItemSpriteExtra*>(sender);
        if (item->getTag()==0) draft.counter=!draft.counter; else draft.info=!draft.info;
        // Replace the button label through its normal sprite.
        auto title=item->getTag()==0?(draft.counter?"Counter ON":"Counter OFF"):(draft.info?"Info ON":"Info OFF");
        auto l=static_cast<CCLabelBMFont*>(item->getNormalImage()); l->setString(title);
    }
    void enable(CCObject* sender) {
        auto i=static_cast<CCMenuItemSpriteExtra*>(sender)->getTag();
        if (i>=0 && static_cast<std::size_t>(i)<draft.ranges.size()) draft.ranges[i].enabled=!draft.ranges[i].enabled;
        drawRows();
    }
    void open(std::optional<std::size_t> index) {
        Range r=index?draft.ranges[*index]:Range{0,0,true};
        auto editor=RangeEditor::create(r,index.has_value(),[this,index](Range value,bool del) {
            auto candidate=draft;
            if (index) {
                if (del) candidate.ranges.erase(candidate.ranges.begin()+*index);
                else candidate.ranges[*index]=value;
            } else if (!del) candidate.ranges.push_back(value);
            if (!validate(candidate)) {
                FLAlertLayer::create("Overlap","Ranges must not overlap.","OK")->show(); return;
            }
            draft=std::move(candidate);
            drawRows();
            list->scrollToTop();
        });
        if (editor) editor->show();
    }
    void add(CCObject*) { open({}); }
    void edit(CCObject* sender) {
        auto i=static_cast<CCMenuItemSpriteExtra*>(sender)->getTag();
        if (i>=0 && static_cast<std::size_t>(i)<draft.ranges.size()) open(static_cast<std::size_t>(i));
    }
    void save(CCObject*) {
        auto str=tps->getString(); double value=0;
        auto res=std::from_chars(str.data(),str.data()+str.size(),value);
        draft.tps=value;
        if (res.ec!=std::errc{} || res.ptr!=str.data()+str.size() || !validate(draft)) {
            FLAlertLayer::create("Invalid settings","Enter a positive finite TPS.","OK")->show(); return;
        }
        applyPreferences(draft); refreshActiveOverlay(); onClose(nullptr);
    }
public:
    static SettingsWindow* create() {
        auto p=new SettingsWindow;
        if (p->setup()) { p->autorelease(); return p; }
        delete p; return nullptr;
    }
};
}
CCNode* makeOverlay() { return Overlay::create(); }
void refreshOverlay(CCNode* n) { if (n) static_cast<Overlay*>(n)->refresh(); }
void showInformation(CCNode* n, timing::Window w) { if (n) static_cast<Overlay*>(n)->show(w); }
void openSettings() { if (auto p=SettingsWindow::create()) p->show(); }
