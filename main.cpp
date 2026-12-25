#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/ui/OverlayManager.hpp>
#include <Geode/ui/Button.hpp>
#include <Geode/ui/NineSlice.hpp>

using namespace geode::prelude;

// variaveis
#define segundos_na_tela 6.f  // tempo q o aviso fica
#define largura 300.f         // largura da noti
#define altura 40.f           // altura da noti
#define distancia_topo 28.f   // distancia pra baixo sei la

static bool emingles() {
    return Mod::get()->getSettingValue<std::string>("idioma") == "English";
}

class vigia : public CCNode, public ThreadMessageDelegate {
    float m_tempo = 9999.f;
    Ref<CCNode> m_aviso;
    Ref<GJMessageThread> m_conversa;
    std::map<std::pair<int, int>, int> m_jaavisadas;

public:
    void tick(float delta) {
        m_tempo += delta;
        auto jogo = GameLevelManager::get();
        if (m_tempo < Mod::get()->getSettingValue<int64_t>("intervalo")) return;
        if (PlayLayer::get() || LevelEditorLayer::get()) return;

        if (GJAccountManager::get()->m_accountID <= 0 || jogo->m_threadMessageDelegate) return;
        m_tempo = 0.f;
        jogo->m_threadMessageDelegate = this;
        jogo->getThreads(0, "", 0, "");
    }

    void soltar() {
        auto jogo = GameLevelManager::get();
        if (jogo->m_threadMessageDelegate == this) jogo->m_threadMessageDelegate = nullptr;
    }

    void threadListFinished(CCArray* conversas, int, int, int) override {
        soltar();
        if (!conversas || PlayLayer::get() || LevelEditorLayer::get()) return;

        int minhaconta = GJAccountManager::get()->m_accountID;
        std::vector<std::string> nomes;
        GJMessageThread* primeira = nullptr;
        int total = 0;
        bool temnova = false;

        for (auto c : CCArrayExt<GJMessageThread*>(conversas)) {
            int naolidas = c->m_isMuted || c->m_isIgnored ? 0 : c->m_unreadCount;
            int& antes = m_jaavisadas[{ minhaconta, c->m_threadID }];
            if (naolidas > antes) temnova = true;
            antes = naolidas;
            if (naolidas <= 0) continue;
            if (!primeira) primeira = c;
            nomes.push_back(c->m_isDM ? c->m_userName : c->m_groupName);
            total += naolidas;
        }
        if (!temnova) return;
        m_conversa = nomes.size() == 1 ? primeira : nullptr;

        bool en = emingles();
        std::string texto;
        if (nomes.size() == 1 && primeira->m_isDM) {
            if (total == 1) texto = en ? fmt::format("{} sent you a message", nomes[0])
                                       : fmt::format("{} te mandou uma mensagem", nomes[0]);
            else texto = en ? fmt::format("{} sent you +{} messages", nomes[0], total)
                            : fmt::format("{} te mandou +{} mensagens", nomes[0], total);
        }
        else if (nomes.size() == 1) {
            texto = en ? fmt::format("new messages in {} ({})", nomes[0], total)
                       : fmt::format("mensagens novas em {} ({})", nomes[0], total);
        }
        else if (nomes.size() == 2) {
            texto = en ? fmt::format("{} and {} have new messages", nomes[0], nomes[1])
                       : fmt::format("{} e {} tem mensagens novas", nomes[0], nomes[1]);
        }
        else {
            texto = en ? fmt::format("{}, {} and {} more have new messages", nomes[0], nomes[1], nomes.size() - 2)
                       : fmt::format("{}, {} e +{} tem mensagens novas", nomes[0], nomes[1], nomes.size() - 2);
        }
        this->mostrar(texto);
    }

    void threadListFailed() override { soltar(); }

    void mostrar(std::string const& texto) {
        if (m_aviso) m_aviso->removeFromParent();

        auto fundo = NineSlice::create("GJ_square01.png");
        fundo->setContentSize({ largura, altura });
        auto letreiro = CCLabelBMFont::create(texto.c_str(), "bigFont.fnt");
        letreiro->limitLabelWidth(largura - 20.f, .5f, .1f);
        letreiro->setPosition({ largura / 2, altura / 2 + 1.f });
        fundo->addChild(letreiro);

        auto botao = Button::createWithNode(fundo, [this](auto) {
            if (PlayLayer::get() || LevelEditorLayer::get()) return;
            if (m_aviso) m_aviso->setVisible(false);
            if (m_conversa) ThreadViewPopup::create(m_conversa)->show();
            else MessageThreadsPage::create()->show();
        });
        auto tela = CCDirector::get()->getWinSize();
        botao->setPosition({ tela.width / 2, tela.height - distancia_topo });
        OverlayManager::get()->addChild(botao);
        m_aviso = botao;

        botao->runAction(CCSequence::create(
            CCDelayTime::create(segundos_na_tela), CCRemoveSelf::create(), nullptr
        ));
    }
};

class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        static vigia* meuvigia = nullptr;
        if (!meuvigia) {
            meuvigia = new vigia();
            meuvigia->init();
            CCScheduler::get()->scheduleSelector(
                schedule_selector(vigia::tick), meuvigia, 1.f, false
            );
        }
        if (Mod::get()->getSettingValue<bool>("teste")) {
            meuvigia->mostrar(emingles() ? "person sent you +3 messages" : "pessoa te mandou +3 mensagens");
        }
        return true;
    }
};
