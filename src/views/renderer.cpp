// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/views/renderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <initializer_list>

#include "jimifight/animations.hpp"
#include "jimifight/assets.hpp"
#include "jimifight/config.hpp"
#include "jimifight/core/events.hpp"
#include "jimifight/core/skills.hpp"
#include "jimifight/views/sprite_fighter.hpp"
#include "jimifight/views/theme.hpp"

namespace jimi {

namespace {

const char* MEMES[] = {"内个内个……", "老吴老吴！", "你干嘛！", "不是哥们？", "这合理吗？", "哈气！", "寄！"};

sf::String toSf(const std::string& s) {
    return sf::String::fromUtf8(s.begin(), s.end());
}

sf::Color rgba(sf::Color c, int alpha) {
    c.a = static_cast<sf::Uint8>(std::clamp(alpha, 0, 255));
    return c;
}

sf::Color lerpColor(sf::Color a, sf::Color b, double t) {
    t = std::clamp(t, 0.0, 1.0);
    return sf::Color(static_cast<sf::Uint8>(std::lround(a.r + (b.r - a.r) * t)),
                     static_cast<sf::Uint8>(std::lround(a.g + (b.g - a.g) * t)),
                     static_cast<sf::Uint8>(std::lround(a.b + (b.b - a.b) * t)),
                     static_cast<sf::Uint8>(std::lround(a.a + (b.a - a.a) * t)));
}

void drawEllipse(sf::RenderTarget& target, float cx, float cy, float rx, float ry, sf::Color fill,
                 sf::Color outline = sf::Color::Transparent, float outlineThickness = 0.f) {
    sf::CircleShape shape(1.f, 40);
    shape.setOrigin(1.f, 1.f);
    shape.setScale(rx, ry);
    shape.setPosition(cx, cy);
    if (fill.a > 0)
        shape.setFillColor(fill);
    else
        shape.setFillColor(sf::Color::Transparent);
    if (outlineThickness > 0.f) {
        shape.setOutlineThickness(outlineThickness);
        shape.setOutlineColor(outline);
    }
    target.draw(shape);
}

void drawArcPolyline(sf::RenderTarget& target, float cx, float cy, float rx, float ry, sf::Color color,
                     int segments = 36) {
    sf::VertexArray va(sf::LinesStrip, segments + 1);
    for (int i = 0; i <= segments; ++i) {
        double t = M_PI * i / segments;
        va[i] = sf::Vertex(sf::Vector2f(cx + rx * static_cast<float>(std::cos(t)),
                                        cy - ry * static_cast<float>(std::sin(t))),
                           color);
    }
    target.draw(va);
}

void drawThickLine(sf::RenderTarget& target, sf::Vector2f a, sf::Vector2f b, sf::Color color,
                   float thickness) {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.001f) return;
    sf::RectangleShape r(sf::Vector2f(len, thickness));
    r.setOrigin(0.f, thickness / 2.f);
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180.f / static_cast<float>(M_PI));
    r.setFillColor(color);
    target.draw(r);
}

void drawRoundedRect(sf::RenderTarget& target, sf::FloatRect rect, sf::Color fill,
                     sf::Color border = sf::Color::Transparent, float borderW = 0.f) {
    sf::RectangleShape r(sf::Vector2f(rect.width, rect.height));
    r.setPosition(rect.left, rect.top);
    r.setFillColor(fill);
    if (borderW > 0.f) {
        r.setOutlineThickness(borderW);
        r.setOutlineColor(border);
    }
    target.draw(r);
}

bool loadFontFile(sf::Font& font, const std::vector<std::string>& candidates) {
    std::error_code ec;
    for (const auto& c : candidates) {
        if (!c.empty() && std::filesystem::exists(c, ec) && font.loadFromFile(c)) return true;
    }
    return false;
}

} // namespace

Fonts::Fonts() {
    std::vector<std::string> normalCandidates;
    std::vector<std::string> boldCandidates;
    if (const char* envFont = std::getenv("JIMIFIGHT_FONT")) {
        if (*envFont) {
            normalCandidates.push_back(envFont);
            boldCandidates.push_back(envFont);
        }
    }
    normalCandidates.push_back((assetPath("fonts/NotoSansSC-Regular.otf")).string());
    normalCandidates.push_back((assetPath("fonts/NotoSansSC-Regular.ttf")).string());
    boldCandidates.push_back((assetPath("fonts/NotoSansSC-Bold.otf")).string());
    boldCandidates.push_back((assetPath("fonts/NotoSansSC-Bold.ttf")).string());
#ifdef _WIN32
    const char* windir = std::getenv("WINDIR");
    std::string wf = windir ? std::string(windir) + "\\Fonts\\" : std::string("C:\\Windows\\Fonts\\");
    normalCandidates.push_back(wf + "msyh.ttc");
    normalCandidates.push_back(wf + "simhei.ttf");
    boldCandidates.push_back(wf + "msyhbd.ttc");
    boldCandidates.push_back(wf + "msyh.ttc");
    boldCandidates.push_back(wf + "simhei.ttf");
#elif defined(__APPLE__)
    normalCandidates.push_back("/System/Library/Fonts/PingFang.ttc");
    boldCandidates.push_back("/System/Library/Fonts/PingFang.ttc");
#else
    normalCandidates.push_back("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc");
    normalCandidates.push_back("/usr/share/fonts/truetype/wqy/wqy-microhei.ttc");
    normalCandidates.push_back("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf");
    boldCandidates.push_back("/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc");
    boldCandidates.push_back("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf");
#endif
    normalOk_ = loadFontFile(normalFont_, normalCandidates);
    boldOk_ = loadFontFile(boldFont_, boldCandidates);
    if (!normalOk_ && boldOk_) {
        normalOk_ = true;
    }
}

Renderer::Renderer(PlayerHints h1, PlayerHints h2) {
    hints_[0] = std::move(h1);
    hints_[1] = std::move(h2);
    hasBackground_ = loadTexture(background_, "backgrounds/park_battle.png");
    hasPortrait_[0] = loadTexture(portraits_[0], "portraits/cream.png");
    hasPortrait_[1] = loadTexture(portraits_[1], "portraits/black.png");
    hasHead_[0] = loadTexture(heads_[0], "backgrounds/head_p1.png");
    hasHead_[1] = loadTexture(heads_[1], "backgrounds/head_p2.png");
    const char* fxNames[4] = {"shockwave", "dust", "speedline", "paw"};
    for (int i = 0; i < 4; ++i) {
        hasFx_[i] = loadTexture(fx_[i], std::string("fx/") + fxNames[i] + ".png");
    }
    try {
        views_[0] = std::make_unique<SpriteFighterView>("p1");
    } catch (...) {
        views_[0].reset();
    }
    try {
        views_[1] = std::make_unique<SpriteFighterView>("p2");
    } catch (...) {
        views_[1].reset();
    }
}

Renderer::~Renderer() = default;

bool Renderer::loadTexture(sf::Texture& tex, const std::string& rel) {
    std::filesystem::path p = assetPath(rel);
    std::error_code ec;
    if (!std::filesystem::exists(p, ec)) return false;
    if (!tex.loadFromFile(p.string())) return false;
    tex.setSmooth(true);
    return true;
}

const sf::Texture* Renderer::portrait(const std::string& style) {
    if (style == "p1" && hasPortrait_[0]) return &portraits_[0];
    if (style == "p2" && hasPortrait_[1]) return &portraits_[1];
    return nullptr;
}

void Renderer::veil(sf::RenderTarget& target, sf::Color color) {
    sf::RectangleShape r(
        sf::Vector2f(static_cast<float>(config::SCREEN_W), static_cast<float>(config::SCREEN_H)));
    r.setFillColor(color);
    target.draw(r);
}

void Renderer::drawTextLeft(sf::RenderTarget& target, const std::string& text, unsigned size, float x,
                            float y, sf::Color color, bool bold, bool shadow) {
    if (text.empty() || !fonts_.ok()) return;
    sf::Text t;
    t.setFont(fonts_.font(bold));
    t.setString(toSf(text));
    t.setCharacterSize(size);
    t.setStyle(bold ? sf::Text::Bold : sf::Text::Regular);
    auto b = t.getLocalBounds();
    t.setOrigin(b.left, b.top);
    if (shadow) {
        t.setFillColor(sf::Color(18, 16, 14));
        t.setPosition(x + 2.f, y + 3.f);
        target.draw(t);
    }
    t.setFillColor(color);
    t.setPosition(x, y);
    target.draw(t);
}

void Renderer::drawResultText(sf::RenderTarget& target, const std::string& text, unsigned size, float x,
                              float y, sf::Color color, bool bold, bool shadow) {
    drawTextLeft(target, text, size, x, y, color, bold, shadow);
}

void Renderer::centeredText(sf::RenderTarget& target, const std::string& text, unsigned size, float y,
                            sf::Color color, float centerX, bool bold, bool shadow) {
    if (text.empty() || !fonts_.ok()) return;
    sf::Text t;
    t.setFont(fonts_.font(bold));
    t.setString(toSf(text));
    t.setCharacterSize(size);
    t.setStyle(bold ? sf::Text::Bold : sf::Text::Regular);
    auto b = t.getLocalBounds();
    t.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
    if (shadow) {
        t.setFillColor(sf::Color(18, 16, 14));
        t.setPosition(centerX + 2.f, y + 3.f);
        target.draw(t);
    }
    t.setFillColor(color);
    t.setPosition(centerX, y);
    target.draw(t);
}

// ── 标题 / 选角 / 结算 ─────────────────────────────
void Renderer::drawTitle(sf::RenderTarget& target, int frame) {
    if (hasBackground_) {
        sf::Sprite bg(background_);
        target.draw(bg);
    } else {
        veil(target, sf::Color(132, 190, 118));
    }
    veil(target, sf::Color(10, 18, 14, 110));
    centeredText(target, "基米斗", 76, 176, sf::Color(255, 246, 216), 640, true, true);
    centeredText(target, "KIMI CLASH", 34, 244, sf::Color(246, 236, 196), 640, true, false);
    centeredText(target, "本地双人 · 横版 2D 轻竞技格斗", 17, 290, sf::Color(228, 236, 228), 640, false,
                 false);
    const char* styles[2] = {"p1", "p2"};
    float centers[2] = {300.f, 980.f};
    for (int i = 0; i < 2; ++i) {
        const sf::Texture* tex = portrait(styles[i]);
        if (tex) {
            float h = 252.f;
            float w = tex->getSize().x * h / tex->getSize().y;
            sf::Sprite s(*tex);
            s.setScale(w / tex->getSize().x, h / tex->getSize().y);
            s.setPosition(centers[i] - w / 2.f, 540.f - h);
            target.draw(s);
        } else {
            const Palette& pal = paletteFor(styles[i]);
            drawEllipse(target, centers[i], 470, 90, 62, pal.body, pal.outline, 3);
        }
    }
    if ((frame / 30) % 2 == 0) {
        centeredText(target, "按 攻击键 或 Enter 开始", 26, 600, sf::Color(255, 238, 170), 640, true, true);
    }
    centeredText(
        target,
        "P1  D/A 移动 · J 爪击 · K 重击 · S 防御(S+J 佯攻) · W 哈气(W+K 撼地掌) · L 闪避 · U 口香糖 · I 决斗",
        15, 652, sf::Color(216, 226, 220), 640, false, false);
    centeredText(target,
                 "P2  ←/→ 移动 · 小1 爪击 · 小2 重击 · ↓ 防御(↓+小1 佯攻) · ↑ 哈气(↑+小2 撼地掌) · 小3 闪避 "
                 "· 小4 口香糖 · 小5 决斗",
                 15, 678, sf::Color(216, 226, 220), 640, false, false);
    centeredText(target, "带方向闪避：前进+闪避=前冲接近 · 后退/无方向=后撤", 15, 702,
                 sf::Color(186, 200, 190), 640, false, false);
}

void Renderer::drawSelect(sf::RenderTarget& target, const std::array<bool, 3>& confirmed, int frame) {
    (void)frame;
    if (hasBackground_) {
        sf::Sprite bg(background_);
        target.draw(bg);
    } else {
        veil(target, sf::Color(132, 190, 118));
    }
    veil(target, sf::Color(10, 18, 14, 145));
    centeredText(target, "确认出战猫咪", 34, 58, sf::Color(255, 244, 214), 640, true, true);
    struct Card {
        float x, y, w, h;
    };
    const Card cards[2] = {{150, 104, 460, 468}, {670, 104, 460, 468}};
    const char* styles[2] = {"p1", "p2"};
    const char* titles[2] = {"玩家1 · 卷毛猫", "玩家2 · 黑猫"};
    const char* subs[2] = {"浅色长毛猫", "深灰短毛猫"};
    for (int i = 0; i < 2; ++i) {
        const Card& c = cards[i];
        const Palette& pal = paletteFor(styles[i]);
        drawRoundedRect(target, {c.x, c.y, c.w, c.h}, sf::Color(16, 22, 18, 175), rgba(pal.glow, 200), 3.f);
        float cx = c.x + c.w / 2.f;
        centeredText(target, titles[i], 26, c.y + 34, sf::Color(250, 248, 238), cx, true, false);
        centeredText(target, subs[i], 15, c.y + 66, sf::Color(186, 196, 188), cx, false, false);
        drawEllipse(target, cx, c.y + 405, 105, 13, sf::Color(10, 16, 12));
        const sf::Texture* tex = portrait(styles[i]);
        if (tex) {
            float h = 300.f;
            float w = tex->getSize().x * h / tex->getSize().y;
            sf::Sprite s(*tex);
            s.setScale(w / tex->getSize().x, h / tex->getSize().y);
            s.setPosition(cx - w / 2.f, c.y + 400 - h);
            target.draw(s);
        }
        std::string key = hints_[i].attackKey.empty() ? "攻击" : hints_[i].attackKey;
        if (confirmed[i + 1]) {
            centeredText(target, "已 确 认 ✓", 26, c.y + 424, sf::Color(150, 242, 164), cx, true, true);
        } else {
            centeredText(target, "按 " + key + " 确认", 26, c.y + 424, sf::Color(255, 236, 170), cx, true,
                         true);
        }
    }
    centeredText(target, "两位玩家各按一次攻击键确认  ·  Enter 直接开始", 17, 612, sf::Color(228, 236, 228),
                 640, false, false);
}

void Renderer::drawResult(sf::RenderTarget& target, Match& match, bool focused) {
    drawBattle(target, match, false, focused);
    veil(target, sf::Color(8, 10, 16, 198));
    std::string text;
    if (match.result == "draw")
        text = "平 局";
    else if (match.result == "p1")
        text = match.p1.name + " 获胜！";
    else
        text = match.p2.name + " 获胜！";
    centeredText(target, text, 76, config::SCREEN_H / 2.f - 90, sf::Color(255, 238, 180), 640, true, true);
    std::string reason;
    if (match.resultReason == "ko")
        reason = "击倒对手";
    else if (match.resultReason == "time_up")
        reason = "时间到 · 比较剩余 HP";
    else if (match.resultReason == "duel_ko")
        reason = "最终决斗 · 击倒对手";
    else if (match.resultReason == "duel_time")
        reason = "最终决斗结束 · 按 HP → 有效点击结算";
    centeredText(target, reason, 34, config::SCREEN_H / 2.f - 20, sf::Color(236, 236, 244), 640, true, true);
    if (match.duel) {
        char buf[200];
        int c1 = match.duel->clicks.count(1) ? match.duel->clicks.at(1) : 0;
        int c2 = match.duel->clicks.count(2) ? match.duel->clicks.at(2) : 0;
        std::snprintf(buf, sizeof(buf), "决斗有效点击  P1 %d  :  %d P2    剩余 HP  %d : %d", c1, c2,
                      match.p1.hp, match.p2.hp);
        centeredText(target, buf, 17, config::SCREEN_H / 2.f + 24, sf::Color(206, 224, 236), 640, false,
                     false);
    }
    if ((match.frame / 30) % 2 == 0) {
        centeredText(target, "按 Enter / 空格 再来一局    Esc 退出", 26, config::SCREEN_H / 2.f + 82,
                     sf::Color(255, 236, 170), 640, true, true);
    }
}

// ── 战斗画面 ───────────────────────────────────────
void Renderer::drawBattle(sf::RenderTarget& target, Match& match, bool showHitboxes, bool focused) {
    updateViewFx(match);
    sf::View defaultView = target.getDefaultView();
    sf::View worldView = defaultView;
    if (match.shakeFrames > 0) {
        double amp = std::min(match.shakePower, 14.0) * std::min(1.0, match.shakeFrames / 5.0);
        double t = match.frame * 1.9;
        float sx = static_cast<float>(std::llround(std::sin(t) * amp));
        float sy = static_cast<float>(std::llround(std::cos(t * 1.3) * amp * 0.7));
        worldView.move(-sx, -sy);
    }
    target.setView(worldView);

    if (hasBackground_) {
        sf::Sprite bg(background_);
        target.draw(bg);
    } else {
        veil(target, sf::Color(126, 188, 112));
    }
    if (match.duel && match.duel->stage == "scramble") {
        veil(target, sf::Color(255, 110, 40, 16));
        drawDuelBackdrop(target, match);
    }
    drawShadow(target, match.p1);
    drawShadow(target, match.p2);
    drawSpriteOrFallback(target, match.p1, match.frame);
    drawSpriteOrFallback(target, match.p2, match.frame);
    drawEffects(target, match);
    drawFur(target);
    drawMemes(target);
    if (showHitboxes) drawDebugBoxes(target, match);

    target.setView(defaultView);
    drawHud(target, match);
    if (!focused && !match.over()) drawFocusBanner(target);
}

void Renderer::drawSpriteOrFallback(sf::RenderTarget& target, const Fighter& f, int frame) {
    int idx = f.styleId == "p2" ? 1 : 0;
    if (views_[idx]) {
        views_[idx]->draw(target, f, frame);
        return;
    }
    const Palette& pal = paletteFor(f.styleId);
    drawEllipse(target, static_cast<float>(f.rect.centerX()), static_cast<float>(f.rect.centerY()), 44, 52,
                pal.body, pal.outline, 3);
    drawEllipse(target, static_cast<float>(f.rect.centerX() + f.facing * 22),
                static_cast<float>(f.rect.y + 32), 26, 22, pal.body, pal.outline, 2);
}

void Renderer::drawShadow(sf::RenderTarget& target, const Fighter& f) {
    drawEllipse(target, static_cast<float>(f.rect.centerX()), config::FLOOR_Y - 1.f,
                (config::FIGHTER_W + 16) / 2.f, 8.f, sf::Color(0, 0, 0, 78));
}

// ── 特效 / 粒子 ─────────────────────────────────────
void Renderer::updateViewFx(const Match& match) {
    if (match.frame == fxFrame_) return;
    fxFrame_ = match.frame;
    if (match.frame == 0) {
        fur_.clear();
        memes_.clear();
        heat_ = 0.0;
    }
    std::vector<FurParticle> alive;
    alive.reserve(fur_.size());
    for (auto& p : fur_) {
        if (p.landed) {
            p.life -= 1;
        } else {
            p.x += p.vx;
            p.y += p.vy;
            p.vy += 0.16;
            p.vx *= 0.985;
            p.rot += p.vr;
            p.life -= 1;
            if (p.y >= p.groundY && p.vy > 0) {
                p.y = p.groundY;
                p.landed = true;
                p.vx = 0.0;
                p.vy = 0.0;
                p.vr = 0.0;
                p.rot = std::uniform_real_distribution<double>(-0.5, 0.5)(rng_);
                p.life = std::min(p.life, 24);
                p.maxLife = std::max(p.maxLife, p.life);
            }
        }
        if (p.life > 0) alive.push_back(p);
    }
    fur_ = std::move(alive);

    for (const auto& ev : match.events) {
        if (!ev) continue;
        if (auto* tap = dynamic_cast<const DuelTap*>(ev.get())) {
            heat_ = std::min(22.0, heat_ + 2.6);
            spawnFurDuel(match, 10 + static_cast<int>(heat_ * 0.35), tap->side);
        } else if (auto* hit = dynamic_cast<const HitLanded*>(ev.get())) {
            if (!hit->blocked) {
                if (config::MEMES_ENABLED && (hit->skill == "slam" || hit->combo >= 3)) {
                    if (std::uniform_real_distribution<double>(0, 1)(rng_) < 0.55) {
                        spawnMeme(hit->x, hit->y - 30);
                    }
                }
                if (hit->skill == "slam") {
                    spawnFur(match.p1, 4);
                    spawnFur(match.p2, 4);
                }
            }
        }
    }

    if (match.duel && match.duel->stage == "scramble") {
        heat_ = std::max(0.0, heat_ - 0.07);
        if (match.frame % 2 == 0) spawnFurDuel(match, 1);
        if (heat_ > 3 && match.frame % 2 == 0) spawnFurDuel(match, 1);
    }

    for (auto& m : memes_)
        m.life -= 1;
    memes_.erase(std::remove_if(memes_.begin(), memes_.end(), [](const Meme& m) { return m.life <= 0; }),
                 memes_.end());
}

void Renderer::spawnFur(const Fighter& f, int count) {
    if (fur_.size() >= 460) return;
    const Palette& pal = paletteFor(f.styleId);
    std::uniform_real_distribution<double> u01(0, 1);
    for (int i = 0; i < count; ++i) {
        double ang = std::uniform_real_distribution<double>(-M_PI * 0.95, -M_PI * 0.05)(rng_);
        if (u01(rng_) < 0.35) ang = std::uniform_real_distribution<double>(0, 2 * M_PI)(rng_);
        double speed = std::uniform_real_distribution<double>(1.6, 5.2)(rng_);
        FurParticle p;
        p.x = f.rect.centerX() + std::uniform_real_distribution<double>(-72, 72)(rng_);
        p.y = f.rect.y + std::uniform_real_distribution<double>(10, config::FIGHTER_H - 12)(rng_);
        p.vx = std::cos(ang) * speed;
        p.vy = std::sin(ang) * speed - 0.8;
        p.rot = std::uniform_real_distribution<double>(0, 2 * M_PI)(rng_);
        p.vr = std::uniform_real_distribution<double>(-0.26, 0.26)(rng_);
        p.life = std::uniform_int_distribution<int>(40, 84)(rng_);
        p.maxLife = 84;
        p.size = std::uniform_int_distribution<int>(6, 12)(rng_);
        p.color = pal.fur[std::uniform_int_distribution<size_t>(0, pal.fur.size() - 1)(rng_)];
        p.groundY = config::FLOOR_Y + std::uniform_real_distribution<double>(-7, 3)(rng_);
        fur_.push_back(p);
    }
}

void Renderer::spawnFurDuel(const Match& match, int count, int side) {
    const Fighter& p1 = match.p1;
    const Fighter& p2 = match.p2;
    double cx = (p1.rect.centerX() + p2.rect.centerX()) / 2.0;
    for (int i = 0; i < count; ++i) {
        if (fur_.size() >= 460) break;
        const Fighter* f = nullptr;
        double px = 0, py = 0;
        if (std::uniform_real_distribution<double>(0, 1)(rng_) < 0.7) {
            int who = side ? side : (std::uniform_real_distribution<double>(0, 1)(rng_) < 0.5 ? 1 : 2);
            f = who == 1 ? &p1 : &p2;
            px = cx + std::uniform_real_distribution<double>(-62, 62)(rng_);
            py = config::FLOOR_Y - std::uniform_real_distribution<double>(36, 132)(rng_);
        } else {
            f = std::uniform_real_distribution<double>(0, 1)(rng_) < 0.5 ? &p1 : &p2;
            px = f->rect.centerX() + std::uniform_real_distribution<double>(-52, 52)(rng_);
            py = f->rect.y + std::uniform_real_distribution<double>(10, 96)(rng_);
        }
        const Palette& pal = paletteFor(f->styleId);
        double dirx = px >= cx ? 1.0 : -1.0;
        FurParticle p;
        p.x = px;
        p.y = py;
        p.vx = dirx * std::uniform_real_distribution<double>(1.2, 6.2)(rng_) +
               std::uniform_real_distribution<double>(-1.8, 1.8)(rng_);
        p.vy = -std::uniform_real_distribution<double>(1.5, 6.8)(rng_);
        p.rot = std::uniform_real_distribution<double>(0, 2 * M_PI)(rng_);
        p.vr = std::uniform_real_distribution<double>(-0.30, 0.30)(rng_);
        p.life = std::uniform_int_distribution<int>(42, 92)(rng_);
        p.maxLife = p.life;
        p.size = std::uniform_int_distribution<int>(7, 14)(rng_);
        p.color = pal.fur[std::uniform_int_distribution<size_t>(0, pal.fur.size() - 1)(rng_)];
        p.groundY = config::FLOOR_Y + std::uniform_real_distribution<double>(-7, 3)(rng_);
        fur_.push_back(p);
    }
}

void Renderer::spawnMeme(double x, double y) {
    Meme m;
    m.x = x + std::uniform_real_distribution<double>(-24, 24)(rng_);
    m.y = y;
    m.text = MEMES[std::uniform_int_distribution<size_t>(0, std::size(MEMES) - 1)(rng_)];
    m.life = 46;
    m.duration = 46;
    memes_.push_back(std::move(m));
}

void Renderer::drawFur(sf::RenderTarget& target) {
    for (const auto& p : fur_) {
        double t = p.life / static_cast<double>(std::max(1, p.maxLife));
        if (p.landed) {
            if (p.life < 4) continue;
            double half = p.size * 0.65;
            double dx = std::cos(p.rot) * half;
            double dy = std::sin(p.rot) * half * 0.28;
            sf::Color col = lerpColor(p.color, sf::Color(60, 80, 56), 0.25);
            drawThickLine(target, sf::Vector2f(static_cast<float>(p.x - dx), static_cast<float>(p.y - dy)),
                          sf::Vector2f(static_cast<float>(p.x + dx), static_cast<float>(p.y + dy)),
                          rgba(col, 255), 3.f);
            continue;
        }
        double length = p.size * (0.55 + 0.75 * std::min(1.0, t + 0.25));
        double dx = std::cos(p.rot) * length;
        double dy = std::sin(p.rot) * length * 0.5;
        drawThickLine(target, sf::Vector2f(static_cast<float>(p.x - dx), static_cast<float>(p.y - dy)),
                      sf::Vector2f(static_cast<float>(p.x + dx), static_cast<float>(p.y + dy)),
                      rgba(p.color, 255), 4.f);
        drawThickLine(target, sf::Vector2f(static_cast<float>(p.x), static_cast<float>(p.y)),
                      sf::Vector2f(static_cast<float>(p.x + dx * 0.35 - dy * 0.35),
                                   static_cast<float>(p.y - dy * 0.35 - dx * 0.35)),
                      rgba(p.color, 255), 2.f);
        sf::Color hi = lerpColor(p.color, sf::Color(255, 255, 255), 0.32);
        drawThickLine(target,
                      sf::Vector2f(static_cast<float>(p.x - dx * 0.8), static_cast<float>(p.y - dy * 0.8)),
                      sf::Vector2f(static_cast<float>(p.x + dx * 0.8), static_cast<float>(p.y + dy * 0.8)),
                      rgba(hi, 255), 1.f);
    }
}

void Renderer::drawDuelBackdrop(sf::RenderTarget& target, const Match& match) {
    float cx = config::SCREEN_W / 2.f;
    float cy = config::FLOOR_Y - 96.f;
    int t = match.frame;
    for (int i = 0; i < 18; ++i) {
        double ang = i * (2 * M_PI / 18) + t * 0.02;
        double inner = 248 + (i % 3) * 26 + 14 * std::sin(t * 0.35 + i);
        double outer = 820;
        int a = 64 + (i % 3) * 34;
        sf::Color col = (i % 2 == 0) ? sf::Color(255, 240, 200, static_cast<sf::Uint8>(a))
                                     : sf::Color(120, 200, 255, static_cast<sf::Uint8>(a / 2));
        sf::Vector2f p0(cx + static_cast<float>(std::cos(ang) * inner),
                        cy + static_cast<float>(std::sin(ang) * inner * 0.55));
        sf::Vector2f p1(cx + static_cast<float>(std::cos(ang) * outer),
                        cy + static_cast<float>(std::sin(ang) * outer * 0.55));
        drawThickLine(target, p0, p1, col, (i % 3 == 0) ? 3.f : 2.f);
    }
    for (int k = 0; k < 3; ++k) {
        int r = 120 + ((t * 4 + k * 70) % 220);
        int alpha = std::max(0, 120 - static_cast<int>(r * 0.45));
        if (alpha > 0) {
            drawArcPolyline(target, cx, static_cast<float>(config::FLOOR_Y - 14), static_cast<float>(r),
                            static_cast<float>(r) * 0.25f,
                            sf::Color(240, 226, 190, static_cast<sf::Uint8>(alpha)));
        }
    }
}

void Renderer::drawMemes(sf::RenderTarget& target) {
    if (!fonts_.ok()) return;
    for (const auto& m : memes_) {
        double t = 1.0 - m.life / static_cast<double>(m.duration);
        float y = static_cast<float>(m.y - t * 44);
        double fade = t < 0.6 ? 1.0 : std::max(0.0, 1.0 - (t - 0.6) / 0.4);
        sf::Text text;
        text.setFont(fonts_.font(true));
        text.setString(toSf(m.text));
        text.setCharacterSize(26);
        text.setStyle(sf::Text::Bold);
        auto b = text.getLocalBounds();
        text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        int alpha = static_cast<int>(255 * fade);
        text.setFillColor(sf::Color(34, 28, 22, alpha));
        text.setPosition(static_cast<float>(m.x) + 1.f, y + 2.f);
        target.draw(text);
        text.setFillColor(sf::Color(255, 244, 200, alpha));
        text.setPosition(static_cast<float>(m.x), y);
        target.draw(text);
    }
}

void Renderer::drawEffects(sf::RenderTarget& target, const Match& match) {
    for (const auto& e : match.effects)
        drawEffect(target, e);
}

void Renderer::drawEffect(sf::RenderTarget& target, const Effect& e) {
    double t = 1.0 - e.timer / static_cast<double>(e.duration);
    double fade = std::max(0.0, 1.0 - t);
    const Palette& pal = paletteFor(e.style);
    float x = static_cast<float>(e.x);
    float y = static_cast<float>(e.y);
    if (e.kind == "spark") {
        float radius = static_cast<float>(e.radius * (0.45 + t * 0.8));
        drawEllipse(target, x, y, radius, radius,
                    sf::Color(255, 238, 190, static_cast<sf::Uint8>(215 * fade)));
        for (int i = 0; i < 4; ++i) {
            double ang = M_PI / 4 + i * M_PI / 2;
            float inner = radius * 0.6f;
            float outer = static_cast<float>(radius * (1.15 + t * 0.45));
            sf::Vector2f p0(x + static_cast<float>(std::cos(ang)) * inner,
                            y + static_cast<float>(std::sin(ang)) * inner);
            sf::Vector2f p1(x + static_cast<float>(std::cos(ang)) * outer,
                            y + static_cast<float>(std::sin(ang)) * outer);
            drawThickLine(target, p0, p1, sf::Color(255, 236, 190), 3.f);
        }
    } else if (e.kind == "block") {
        float radius = static_cast<float>(e.radius * (0.65 + t * 0.45));
        sf::CircleShape ring(radius, 40);
        ring.setOrigin(radius, radius);
        ring.setPosition(x, y);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(std::max(2.f, static_cast<float>(5 * fade)));
        ring.setOutlineColor(sf::Color(150, 225, 255, static_cast<sf::Uint8>(235 * fade)));
        target.draw(ring);
    } else if (e.kind == "shockwave") {
        if (hasFx_[0]) {
            float w = std::max(8.f, static_cast<float>(e.radius * 1.5 * (0.5 + 0.7 * t)));
            float h = std::max(4.f, w * fx_[0].getSize().y / fx_[0].getSize().x);
            sf::Sprite s(fx_[0]);
            s.setScale(w / fx_[0].getSize().x, h / fx_[0].getSize().y);
            s.setPosition(std::round(x - w / 2.f), std::round(y + 14.f - h));
            s.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(240 * fade)));
            target.draw(s);
        } else {
            drawEllipse(target, x, y, static_cast<float>(e.radius * (0.35 + 0.9 * t)),
                        24.f * static_cast<float>(0.5 + 0.9 * t), sf::Color::Transparent,
                        sf::Color(244, 232, 192, static_cast<sf::Uint8>(230 * fade)), 4.f);
        }
    } else if (e.kind == "dust") {
        if (hasFx_[1]) {
            for (int i = 0; i < 3; ++i) {
                float off = static_cast<float>((i - 1) * e.radius * 0.55 * (0.5 + t));
                float py = y - 10.f - static_cast<float>(t * 26) - (i % 2) * 8.f;
                float sc = static_cast<float>(std::max(0.25, 1.05 - 0.55 * t));
                float w = std::max(8.f, fx_[1].getSize().x * sc);
                float h = std::max(6.f, fx_[1].getSize().y * sc);
                sf::Sprite s(fx_[1]);
                s.setScale(w / fx_[1].getSize().x, h / fx_[1].getSize().y);
                s.setPosition(std::round(x + off - w / 2.f), std::round(py - h / 2.f));
                s.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(215 * fade)));
                target.draw(s);
            }
        }
    } else if (e.kind == "speedline") {
        float half = static_cast<float>(e.radius * (0.45 + t));
        for (int i = 0; i < 4; ++i) {
            float ly = y + (i - 1.5f) * 13.f;
            sf::RectangleShape r(sf::Vector2f(static_cast<float>(half * 1.6), 3.f));
            r.setPosition(std::round(x - half), std::round(ly));
            r.setFillColor(rgba(pal.glow, static_cast<int>(200 * fade)));
            target.draw(r);
        }
    } else if (e.kind == "paw") {
        if (hasFx_[3]) {
            float sc = static_cast<float>(1.6 + 0.5 * t);
            float w = std::max(8.f, fx_[3].getSize().x * sc);
            float h = std::max(8.f, fx_[3].getSize().y * sc);
            sf::Sprite s(fx_[3]);
            s.setScale(w / fx_[3].getSize().x, h / fx_[3].getSize().y);
            s.setPosition(std::round(x - w / 2.f), std::round(y - h / 2.f));
            s.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(225 * fade)));
            target.draw(s);
        }
    } else if (e.kind == "ring") {
        float radius = static_cast<float>(e.radius * (0.25 + t * 0.95));
        sf::CircleShape ring(radius, 36);
        ring.setOrigin(radius, radius);
        ring.setPosition(x, y);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(std::max(2.f, static_cast<float>(10 * fade)));
        ring.setOutlineColor(rgba(pal.accent, static_cast<int>(230 * fade)));
        target.draw(ring);
    } else if (e.kind == "text") {
        if (!fonts_.ok()) return;
        float ty = y - static_cast<float>(t * 44);
        sf::Text text;
        text.setFont(fonts_.font(true));
        text.setString(toSf(e.text));
        text.setCharacterSize(26);
        text.setStyle(sf::Text::Bold);
        auto b = text.getLocalBounds();
        text.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        int alpha = static_cast<int>(255 * fade);
        text.setFillColor(sf::Color(34, 28, 22, alpha));
        text.setPosition(x + 1.f, ty + 2.f);
        target.draw(text);
        text.setFillColor(sf::Color(255, 244, 200, alpha));
        text.setPosition(x, ty);
        target.draw(text);
    } else {
        float radius = static_cast<float>(e.radius * (0.4 + t));
        drawEllipse(target, x, y, radius, radius, rgba(pal.glow, static_cast<int>(200 * fade)));
    }
}

void Renderer::drawDebugBoxes(sf::RenderTarget& target, const Match& match) {
    const Fighter* fs[2] = {&match.p1, &match.p2};
    for (const Fighter* f : fs) {
        sf::Color color = f->isInvulnerable() ? sf::Color(255, 224, 88) : sf::Color(96, 255, 128);
        drawRoundedRect(target,
                        {static_cast<float>(f->rect.x), static_cast<float>(f->rect.y),
                         static_cast<float>(f->rect.w), static_cast<float>(f->rect.h)},
                        sf::Color::Transparent, color, 2.f);
        auto box = f->rawActiveBox();
        if (box) {
            drawRoundedRect(target,
                            {static_cast<float>(box->x), static_cast<float>(box->y),
                             static_cast<float>(box->w), static_cast<float>(box->h)},
                            sf::Color::Transparent, sf::Color(255, 72, 72), 2.f);
        }
    }
}

// ── HUD ────────────────────────────────────────────
void Renderer::drawHud(sf::RenderTarget& target, const Match& match) {
    drawRoundedRect(target, {0, 0, static_cast<float>(config::SCREEN_W), 108}, sf::Color(8, 18, 14, 122));
    drawPlayerPanel(target, match, match.p1, true, hints_[0]);
    drawPlayerPanel(target, match, match.p2, false, hints_[1]);
    drawCenterInfo(target, match);
    drawHints(target);
}

void Renderer::drawPlayerPanel(sf::RenderTarget& target, const Match& match, const Fighter& f, bool left,
                               const PlayerHints&) {
    (void)match;
    float barW = 470.f, barH = 22.f;
    float x = left ? 40.f : config::SCREEN_W - 40.f - barW;
    float y = 42.f;

    const sf::Texture* head = nullptr;
    if (f.styleId == "p1" && hasHead_[0]) head = &heads_[0];
    if (f.styleId == "p2" && hasHead_[1]) head = &heads_[1];
    float iconW = 0.f;
    if (head) {
        float iconH = 38.f;
        iconW = std::max(1.f, head->getSize().x * iconH / head->getSize().y);
        sf::Sprite icon(*head);
        icon.setScale(iconW / head->getSize().x, iconH / head->getSize().y);
        float ix = left ? x - 2.f : x + barW - iconW + 2.f;
        icon.setPosition(ix, 2.f);
        target.draw(icon);
        iconW += 8.f;
    }
    if (fonts_.ok()) {
        sf::Text nameText;
        nameText.setFont(fonts_.font(true));
        nameText.setString(toSf(f.name));
        nameText.setCharacterSize(26);
        nameText.setStyle(sf::Text::Bold);
        auto nb = nameText.getLocalBounds();
        float nx = left ? x + iconW : x + barW - iconW - nb.width;
        nameText.setPosition(nx + 2.f, 11.f);
        nameText.setFillColor(sf::Color(20, 24, 20));
        target.draw(nameText);
        nameText.setPosition(nx, 9.f);
        nameText.setFillColor(sf::Color(250, 248, 240));
        target.draw(nameText);
    }

    drawRoundedRect(target, {x - 3, y - 3, barW + 6, barH + 6}, sf::Color(20, 22, 34),
                    sf::Color(226, 226, 232), 2.f);
    double ratio = std::clamp(f.hp / static_cast<double>(f.maxHp), 0.0, 1.0);
    if (ratio > 0) {
        float fillW = std::max(2.f, static_cast<float>(std::round((barW - 4) * ratio)));
        float fx = left ? x + 2.f : x + barW - 2.f - fillW;
        sf::Color color = ratio > 0.25 ? sf::Color(238, 84, 84) : sf::Color(255, 130, 70);
        drawRoundedRect(target, {fx, y + 2, fillW, barH - 4}, color);
    }

    float meterW = 360.f, meterH = 12.f;
    float mx = left ? x : x + barW - meterW;
    float my = y + barH + 10.f;
    drawRoundedRect(target, {mx - 2, my - 2, meterW + 4, meterH + 4}, sf::Color(16, 18, 30),
                    sf::Color(72, 84, 116), 2.f);
    double ratioE = std::clamp(f.energy / config::MAX_ENERGY, 0.0, 1.0);
    float fillW = static_cast<float>(std::round(meterW * ratioE));
    if (fillW > 0) {
        float fx = left ? mx : mx + meterW - fillW;
        sf::Color ec = f.energy > 15 ? sf::Color(86, 190, 255) : sf::Color(255, 150, 90);
        drawRoundedRect(target, {fx, my, fillW, meterH}, ec);
    }

    struct Part {
        std::string text;
        sf::Color color;
    };
    std::vector<Part> parts;
    char buf[64];
    if (f.gumCd <= 0) {
        parts.push_back({"口香糖 就绪", sf::Color(156, 240, 170)});
    } else {
        std::snprintf(buf, sizeof(buf), "口香糖 %.1fs", f.gumCd / 60.0);
        parts.push_back({buf, sf::Color(176, 184, 198)});
    }
    if (f.feintBuff > 0) {
        std::snprintf(buf, sizeof(buf), "佯攻优势 %.1fs", f.feintBuff / 60.0);
        parts.push_back({buf, sf::Color(255, 226, 130)});
    }
    float px = left ? x : x + barW;
    for (const auto& part : parts) {
        if (!fonts_.ok()) break;
        sf::Text t;
        t.setFont(fonts_.font(false));
        t.setString(toSf(part.text));
        t.setCharacterSize(15);
        auto b = t.getLocalBounds();
        if (left) {
            t.setPosition(px, 86.f);
            px += b.width + 14.f;
        } else {
            px -= b.width;
            t.setPosition(px, 86.f);
            px -= 14.f;
        }
        t.setFillColor(part.color);
        target.draw(t);
    }
}

void Renderer::drawCenterInfo(sf::RenderTarget& target, const Match& match) {
    float cx = config::SCREEN_W / 2.f;
    const FinalDuel* duel = match.duel.get();
    char buf[128];
    if (!duel) {
        int secs = static_cast<int>(std::ceil(match.timeLeft / 60.0));
        sf::Color color(248, 248, 252);
        if (match.timeLeft <= 600) color = sf::Color(255, 206, 90);
        if (match.timeLeft <= 180) color = sf::Color(255, 112, 96);
        std::snprintf(buf, sizeof(buf), "%d", secs);
        centeredText(target, buf, 46, 40, color, cx, true, true);
        centeredText(target, match.timeLeft <= 600 ? "最后 10 秒！" : "剩余时间", 15, 76,
                     match.timeLeft <= 600 ? sf::Color(255, 206, 90) : sf::Color(196, 204, 212), cx, false,
                     false);
        const Fighter* fs[2] = {&match.p1, &match.p2};
        for (int i = 0; i < 2; ++i) {
            if (match.canStartDuel(*fs[i]) && (match.frame / 15) % 2 == 0) {
                std::string key = hints_[i].ultimateKey.empty() ? "决斗键" : hints_[i].ultimateKey;
                centeredText(target, fs[i]->name + " 按 " + key + " 发起最终决斗！", 26, 98,
                             sf::Color(255, 214, 96), cx, true, true);
            }
        }
        std::vector<std::string> lines;
        if (match.p1.comboHits >= 2) {
            lines.push_back(match.p2.name + " 连击 ×" + std::to_string(match.p1.comboHits));
        }
        if (match.p2.comboHits >= 2) {
            lines.push_back(match.p1.name + " 连击 ×" + std::to_string(match.p2.comboHits));
        }
        for (size_t i = 0; i < lines.size(); ++i) {
            centeredText(target, lines[i], 17, 124.f + static_cast<float>(i) * 22.f, sf::Color(255, 180, 96),
                         cx, false, true);
        }
    } else {
        if (duel->stage == "scramble") {
            std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(std::ceil(duel->timer / 60.0)));
            centeredText(target, buf, 46, 40, sf::Color(255, 214, 96), cx, true, true);
            centeredText(target, "最终决斗！", 17, 76, sf::Color(255, 214, 96), cx, false, false);
        } else if (duel->stage == "approach") {
            centeredText(target, "最终决斗", 34, 36, sf::Color(255, 214, 96), cx, true, true);
            centeredText(target, "逼近！", 17, 76, sf::Color(255, 226, 150), cx, false, false);
        } else {
            centeredText(target, "最终决斗", 34, 36, sf::Color(255, 214, 96), cx, true, true);
            centeredText(target, "结束！", 17, 76, sf::Color(255, 226, 150), cx, false, false);
        }
        int c1 = duel->clicks.count(1) ? duel->clicks.at(1) : 0;
        int c2 = duel->clicks.count(2) ? duel->clicks.at(2) : 0;
        std::snprintf(buf, sizeof(buf), "有效点击  P1 %d  :  %d P2", c1, c2);
        centeredText(target, buf, 17, 100, sf::Color(238, 240, 248), cx, false, true);
    }
}

void Renderer::drawHints(sf::RenderTarget& target) {
    drawRoundedRect(target, {0, 614, static_cast<float>(config::SCREEN_W), 106}, sf::Color(8, 16, 12, 118));
    float y = 622.f;
    if (fonts_.ok()) {
        for (size_t i = 0; i < hints_[0].lines.size(); ++i) {
            drawTextLeft(target, hints_[0].lines[i], 15, 40.f, y + static_cast<float>(i) * 21.f,
                         sf::Color(232, 238, 228), false, false);
        }
        for (size_t i = 0; i < hints_[1].lines.size(); ++i) {
            sf::Text t;
            t.setFont(fonts_.font(false));
            t.setString(toSf(hints_[1].lines[i]));
            t.setCharacterSize(15);
            auto b = t.getLocalBounds();
            drawTextLeft(target, hints_[1].lines[i], 15, config::SCREEN_W - 40.f - b.width,
                         y + static_cast<float>(i) * 21.f, sf::Color(232, 238, 228), false, false);
        }
    }
    centeredText(target, "带方向闪避：前进+闪避=前冲接近 · 后退/无方向=后撤", 15, 652,
                 sf::Color(196, 208, 198), 640, false, false);
    centeredText(target, "F1 判定框 · Esc 退出", 15, 674, sf::Color(196, 208, 198), 640, false, false);
}

void Renderer::drawFocusBanner(sf::RenderTarget& target) {
    float w = 430.f;
    sf::FloatRect box(config::SCREEN_W / 2.f - w / 2.f, 150.f, w, 56.f);
    drawRoundedRect(target, box, sf::Color(14, 12, 28, 205), sf::Color(255, 220, 120, 190), 2.f);
    centeredText(target, "窗口未激活：点击游戏画面后再按键", 26, 178.f, sf::Color(255, 232, 150), 640, true,
                 false);
}

} // namespace jimi
