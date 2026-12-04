#include "State.hpp"
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <Geode/ui/Notification.hpp>
#include <Geode/ui/Layout.hpp>
using namespace geode::prelude;

static void note(char const* t, NotificationIcon i = NotificationIcon::Info) {
    Notification::create(t, i, 1.5f)->show();
}

// Etiqueta que nunca se sale de su ancho máximo (evita textos encimados)
static void fit(CCLabelBMFont* l, float base, float maxW) {
    l->setScale(base);
    float w = l->getContentSize().width * base;
    if (maxW > 0 && w > maxW) l->setScale(base * maxW / w);
}
static CCLabelBMFont* lbl(CCNode* p, std::string const& t, CCPoint pos, float scale = .5f,
                          CCPoint anchor = {0, .5f}, float maxW = 150.f, char const* font = "bigFont.fnt") {
    auto l = CCLabelBMFont::create(t.c_str(), font);
    l->setAnchorPoint(anchor); l->setPosition(pos); fit(l, scale, maxW);
    p->addChild(l);
    return l;
}

class NBPanel : public Popup {
    std::vector<CCMenu*> m_pages;
    std::vector<ButtonSprite*> m_tabs;
    CCLabelBMFont *m_speedLbl = nullptr, *m_status = nullptr, *m_a1 = nullptr, *m_a2 = nullptr, *m_a3 = nullptr;
    ButtonSprite* m_trainSpr = nullptr;
    ScrollLayer* m_scroll = nullptr;
    float H = 270.f;

    CCMenu* newPage() {
        auto m = CCMenu::create();
        m->setPosition(0, 0);
        m->setContentSize(m_mainLayer->getContentSize());
        m_mainLayer->addChild(m);
        m_pages.push_back(m);
        return m;
    }
    void showPage(size_t n) {
        for (size_t i = 0; i < m_pages.size(); i++) {
            m_pages[i]->setVisible(i == n);
            m_tabs[i]->updateBGImage(i == n ? "GJ_button_01.png" : "GJ_button_04.png");
        }
    }
    void toggleRow(CCMenu* p, char const* name, float y, bool on, std::function<void(bool)> fn) {
        lbl(p, name, {112, y}, .55f, {0, .5f}, 170.f);
        auto t = CCMenuItemExt::createTogglerWithStandardSprites(.65f, [fn](CCMenuItemToggler* t) { fn(!t->isToggled()); });
        t->toggle(on); t->setPosition(335, y);
        p->addChild(t);
    }
    CCMenuItemSpriteExtra* button(CCMenu* p, char const* txt, float w, CCPoint pos, std::function<void()> fn,
                                  char const* bg = "GJ_button_04.png", ButtonSprite** out = nullptr) {
        auto spr = ButtonSprite::create(txt, (int)w, true, "bigFont.fnt", bg, 26.f, .55f);
        auto b = CCMenuItemExt::createSpriteExtra(spr, [fn](CCMenuItemSpriteExtra*) { fn(); });
        b->setPosition(pos); p->addChild(b);
        if (out) *out = spr;
        return b;
    }

    void buildCheats() {
        auto p = newPage(); auto& s = nb::S();
        float y = H - 75;
        toggleRow(p, "Noclip", y, s.noclip, [](bool v) { nb::S().noclip = v; Mod::get()->setSavedValue("noclip", v); });
        toggleRow(p, "Speed hack", y - 36, s.speedOn, [](bool v) { nb::S().speedOn = v; Mod::get()->setSavedValue("speedOn", v); });
        m_speedLbl = lbl(p, fmt::format("Velocidad {:.2f}x", s.speed), {112, y - 72}, .5f, {0, .5f}, 120.f);
        auto step = [this](float d) {
            auto& s = nb::S();
            s.speed = std::clamp(std::round((s.speed + d) * 100.f) / 100.f, .1f, 5.f);
            Mod::get()->setSavedValue("speed", s.speed);
            m_speedLbl->setString(fmt::format("Velocidad {:.2f}x", s.speed).c_str());
            fit(m_speedLbl, .5f, 120.f);
        };
        button(p, "-", 26, {270, y - 72}, [step] { step(-.1f); });
        button(p, "+", 26, {335, y - 72}, [step] { step(.1f); });
    }
    void buildVisual() {
        auto p = newPage(); auto& s = nb::S();
        float y = H - 75;
        toggleRow(p, "Hitboxes", y, s.hitboxes, [](bool v) { nb::S().hitboxes = v; Mod::get()->setSavedValue("hitboxes", v); });
        toggleRow(p, "Info en pantalla", y - 36, s.info, [](bool v) { nb::S().info = v; Mod::get()->setSavedValue("info", v); });
    }

    void onRec(int i) {
        auto& s = nb::S();
        if (i == 0) { s.mode = nb::Mode::Record; s.armed = false; s.rec.clear(); note("Grabando: reinicia el nivel"); }
        else if (i == 1) { s.mode = nb::Mode::Idle; s.armed = false; note("Detenido"); }
        else {
            if (s.rec.empty()) return note("No hay nada que guardar", NotificationIcon::Error);
            nb::save(fmt::format("macro_{}", (long long)std::time(nullptr)), s.rec);
            note("Macro guardada", NotificationIcon::Success);
            refreshList();
        }
    }
    void refreshList() {
        m_scroll->m_contentLayer->removeAllChildren();
        auto names = nb::list();
        if (names.empty()) {
            auto n = CCNode::create(); n->setContentSize({250, 28});
            lbl(n, "Sin macros guardadas", {125, 14}, .4f, {.5f, .5f}, 220.f);
            m_scroll->m_contentLayer->addChild(n);
        }
        for (auto const& name : names) {
            auto row = CCNode::create(); row->setContentSize({250, 28});
            lbl(row, name, {8, 14}, .45f, {0, .5f}, 135.f);
            auto m = CCMenu::create(); m->setPosition(0, 0); m->setContentSize({250, 28});
            row->addChild(m);
            button(m, "Play", 44, {185, 14}, [name] {
                auto& s = nb::S();
                if (nb::load(name, s.play)) { s.mode = nb::Mode::Play; s.armed = false; note("Reinicia el nivel para reproducir"); }
            }, "GJ_button_01.png");
            button(m, "X", 24, {232, 14}, [this, name] {
                nb::remove(name);
                Loader::get()->queueInMainThread([self = Ref(this)] { self->refreshList(); });
            }, "GJ_button_06.png");
            m_scroll->m_contentLayer->addChild(row);
        }
        m_scroll->m_contentLayer->updateLayout();
    }
    void buildMacros() {
        auto p = newPage();
        char const* names[3] = {"Grabar", "Parar", "Guardar"};
        for (int i = 0; i < 3; i++) button(p, names[i], 70, {145.f + i * 85.f, H - 70}, [this, i] { onRec(i); });
        m_status = lbl(p, "Macros guardadas", {230, H - 98}, .4f, {.5f, .5f}, 240.f);
        auto bg = CCScale9Sprite::create("square02b_001.png");
        bg->setColor({0, 0, 0}); bg->setOpacity(100); bg->setContentSize({250, 140});
        bg->setAnchorPoint({0, 0}); bg->setPosition(105, 20); p->addChild(bg);
        m_scroll = ScrollLayer::create({250, 140});
        m_scroll->setPosition(105, 20);
        m_scroll->m_contentLayer->setLayout(ColumnLayout::create()->setAxisReverse(true)
            ->setAxisAlignment(AxisAlignment::End)->setAutoGrowAxis(140.f)->setGap(4.f));
        p->addChild(m_scroll);
        refreshList();
    }
    void buildAI() {
        auto p = newPage();
        lbl(p, "Juega en practica y reinicia", {230, H - 75}, .4f, {.5f, .5f}, 250.f);
        lbl(p, "el nivel. La red aprende sola y", {230, H - 92}, .4f, {.5f, .5f}, 250.f);
        lbl(p, "guarda la macro al ganar.", {230, H - 109}, .4f, {.5f, .5f}, 250.f);
        button(p, nb::S().mode == nb::Mode::Train ? "Detener" : "Entrenar", 110, {165, H - 145}, [this] {
            auto& s = nb::S();
            if (s.mode == nb::Mode::Train) { s.mode = nb::Mode::Idle; s.armed = false; m_trainSpr->setString("Entrenar"); }
            else {
                if (s.evo.pop.empty()) s.evo.init();
                s.mode = nb::Mode::Train; s.armed = false; s.noclip = s.noclip;
                m_trainSpr->setString("Detener"); note("Reinicia el nivel para empezar");
            }
        }, "GJ_button_01.png", &m_trainSpr);
        button(p, "Reiniciar", 110, {295, H - 145}, [] { nb::S().evo.init(); note("Poblacion reiniciada"); }, "GJ_button_06.png");
        m_a1 = lbl(p, "", {112, H - 190}, .45f, {0, .5f}, 240.f);
        m_a2 = lbl(p, "", {112, H - 212}, .45f, {0, .5f}, 240.f);
        m_a3 = lbl(p, "", {112, H - 234}, .45f, {0, .5f}, 240.f);
    }
    void tick(float) {
        auto& s = nb::S();
        auto set = [](CCLabelBMFont* l, std::string t) { if (l) { l->setString(t.c_str()); fit(l, .45f, 240.f); } };
        set(m_a1, fmt::format("Generacion: {}", s.evo.gen));
        set(m_a2, fmt::format("Individuo: {}/{}", s.evo.pop.empty() ? 0 : s.evo.cur + 1, s.evo.pop.size()));
        set(m_a3, fmt::format("Mejor distancia: {:.0f}", s.evo.best.fit));
    }

    bool init() {
        if (!Popup::init(380.f, 270.f)) return false;
        this->setTitle("Nebula Bot");
        H = m_mainLayer->getContentSize().height;
        auto tabs = CCMenu::create(); tabs->setPosition(0, 0);
        m_mainLayer->addChild(tabs);
        char const* names[4] = {"Cheats", "Visual", "Macros", "IA"};
        for (int i = 0; i < 4; i++) {
            ButtonSprite* spr = nullptr;
            button(tabs, names[i], 70, {52, H - 70.f - i * 38.f}, [this, i] { showPage(i); }, "GJ_button_04.png", &spr);
            m_tabs.push_back(spr);
        }
        auto line = CCLayerColor::create({255, 255, 255, 40}, 1, H - 70);
        line->setPosition(96, 20); m_mainLayer->addChild(line);
        buildCheats(); buildVisual(); buildMacros(); buildAI();
        showPage(0);
        this->schedule(schedule_selector(NBPanel::tick), .2f);
        return true;
    }
public:
    static NBPanel* create() {
        auto r = new NBPanel();
        if (r->init()) { r->autorelease(); return r; }
        CC_SAFE_DELETE(r);
        return nullptr;
    }
};

// Botón flotante arrastrable
class FloatBtn : public CCLayer {
    CCSprite* m_spr = nullptr;
    CCPoint m_start, m_last;
    bool m_moved = false;
public:
    static FloatBtn* create() {
        auto r = new FloatBtn();
        if (r->init()) { r->autorelease(); return r; }
        CC_SAFE_DELETE(r);
        return nullptr;
    }
    bool init() override {
        if (!CCLayer::init()) return false;
        auto win = CCDirector::get()->getWinSize();
        auto m = Mod::get();
        m_spr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn02_001.png");
        m_spr->setScale(.7f);
        m_spr->setPosition({m->getSavedValue<float>("btn-x", win.width - 40), m->getSavedValue<float>("btn-y", win.height - 40)});
        this->addChild(m_spr);
        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchEnabled(true);
        return true;
    }
    void registerWithTouchDispatcher() override {
        CCTouchDispatcher::get()->addTargetedDelegate(this, -200, true);
    }
    bool ccTouchBegan(CCTouch* t, CCEvent*) override {
        auto loc = t->getLocation();
        if (!m_spr->boundingBox().containsPoint(this->convertToNodeSpace(loc))) return false;
        m_start = m_last = loc; m_moved = false;
        m_spr->setScale(.62f);
        return true;
    }
    void ccTouchMoved(CCTouch* t, CCEvent*) override {
        auto loc = t->getLocation();
        if (!m_moved && ccpDistance(loc, m_start) > 8.f) m_moved = true;
        if (m_moved) {
            auto win = CCDirector::get()->getWinSize();
            auto p = m_spr->getPosition() + (loc - m_last);
            p.x = std::clamp(p.x, 20.f, win.width - 20.f);
            p.y = std::clamp(p.y, 20.f, win.height - 20.f);
            m_spr->setPosition(p);
        }
        m_last = loc;
    }
    void ccTouchEnded(CCTouch*, CCEvent*) override {
        m_spr->setScale(.7f);
        if (m_moved) {
            Mod::get()->setSavedValue("btn-x", m_spr->getPositionX());
            Mod::get()->setSavedValue("btn-y", m_spr->getPositionY());
        } else if (auto p = NBPanel::create()) p->show();
    }
    void ccTouchCancelled(CCTouch*, CCEvent*) override { m_spr->setScale(.7f); }
};

class $modify(NBPause, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        this->addChild(FloatBtn::create(), 200);
    }
};
