#include "PlayState.h"

#include "../core/Constants.h"
#include "../core/GameMetrics.h"
#include "../core/GameSettings.h"
#include "../core/InputManager.h"
#include "../core/SaveData.h"
#include "../core/SoundManager.h"
#include "../util/Collision.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <iomanip>
#include <random>
#include <sstream>

namespace
{
    constexpr int InfoIconSize = 32;
    constexpr int EmptyIconLeft = 832;
    constexpr int FullIconLeft = 992;
    constexpr int HeartIconTop = 0;
    constexpr int StarIconTop = 42;
    constexpr int StockSlotCount = 8;
    constexpr float InfoIconScale = 0.75f;
    constexpr float InfoIconStep = 27.0f;
    constexpr std::array<std::uint32_t, 4> PointTargets = { 150, 300, 666, 9999 };
    constexpr std::size_t PointLifeRewardCount = 3;
    constexpr float CollectionBorderY = 181.0f;
    constexpr float ItemBorderIntroDuration = 3.0f;
    constexpr std::size_t LargeFairyBlueDropCount = 12;
    constexpr std::size_t SmallFairyBlueDropCount = 3;
    constexpr std::size_t WispBlueDropCount = 2;
    constexpr std::size_t YinYangBlueDropCount = 4;
    constexpr float LaserFrameDamage = 1.35f;
    constexpr float BombFrameDamage = 4.0f;
    constexpr float GrazeMargin = 28.0f;
    constexpr std::uint32_t GrazeScoreValue = 10;
    constexpr float StageOneFirstEnd = 15.0f;
    constexpr float StageOneSecondStart = 15.0f;
    constexpr float StageOneSecondEnd = 32.0f;
    constexpr float SpellEntryCooldown = 1.45f;

    float randomFloat(float min, float max)
    {
        static std::mt19937 engine(std::random_device{}());
        std::uniform_real_distribution<float> distribution(min, max);
        return distribution(engine);
    }

    std::optional<std::size_t> bossSpellIndex(std::size_t phaseIndex)
    {
        if (phaseIndex == 1 || phaseIndex == 3 || phaseIndex == 5 || phaseIndex == 7)
        {
            return (phaseIndex - 1) / 2;
        }
        if (phaseIndex == 8)
        {
            return 4;
        }

        return std::nullopt;
    }

    BulletEmitterConfig aimedConfig(BulletType type,
                                    std::size_t color,
                                    std::size_t count,
                                    float spread,
                                    float speed,
                                    float interval,
                                    float scale = 2.0f)
    {
        BulletEmitterConfig config;
        config.type = type;
        config.colorIndex = color;
        config.bulletCount = count;
        config.directionDegrees = 0.0f;
        config.angleStepDegrees = spread;
        config.bulletSpeed = speed;
        config.fireInterval = interval;
        config.visualScale = scale;
        config.aimAtTarget = true;
        config.alignBulletToVelocity = true;
        return config;
    }

    BulletEmitterConfig fixedConfig(BulletType type,
                                    std::size_t color,
                                    std::size_t count,
                                    float direction,
                                    float spread,
                                    float speed,
                                    float interval,
                                    float scale = 2.0f)
    {
        BulletEmitterConfig config;
        config.type = type;
        config.colorIndex = color;
        config.bulletCount = count;
        config.directionDegrees = direction;
        config.angleStepDegrees = spread;
        config.bulletSpeed = speed;
        config.fireInterval = interval;
        config.visualScale = scale;
        config.aimAtTarget = false;
        config.alignBulletToVelocity = true;
        return config;
    }

    sf::Vector2f directionVector(float degrees, float speed = 1.0f)
    {
        const float radians = degrees * 3.14159265358979323846f / 180.0f;
        return {
            std::sin(radians) * speed,
            -std::cos(radians) * speed
        };
    }

    float directionFromVector(sf::Vector2f vector)
    {
        return std::atan2(vector.x, -vector.y) * 180.0f / 3.14159265358979323846f;
    }

    sf::View playAreaClipView()
    {
        sf::View view(sf::FloatRect(
            { Constants::PlayAreaLeft, Constants::PlayAreaTop },
            { Constants::PlayAreaWidth, Constants::PlayAreaHeight }));
        view.setViewport(sf::FloatRect(
            {
                Constants::PlayAreaLeft / Constants::WindowWidth,
                Constants::PlayAreaTop / Constants::WindowHeight
            },
            {
                Constants::PlayAreaWidth / Constants::WindowWidth,
                Constants::PlayAreaHeight / Constants::WindowHeight
            }));
        return view;
    }

}

PlayState::PlayState()
    : GameState(StateID::Play)
    , playArea({ Constants::PlayAreaWidth, Constants::PlayAreaHeight })
    , sidePanel({ Constants::WindowWidth - Constants::PlayAreaWidth - Constants::PlayAreaLeft * 2.0f, Constants::WindowHeight })
    , player()
    , playerBomb()
    , playerWeapon()
    , bossEnemy()
    , breakEffects()
    , largeFairy()
    , largeFairyEmitter()
    , bossPhases()
    , bossEmitters()
    , largeFairies()
    , smallFairies()
    , wispEnemies()
    , yinYangEnemies()
    , stageEmitters()
    , freeStageEmitters()
    , fourthNonLaserBursts()
    , fourthSpellBoundaryBursts()
    , fourthSpellFixedBullets()
    , fourthSpellMovingOrbs()
    , fourthSpellBloomSources()
    , greenPointManager()
    , bluePointManager()
    , infoTexture()
    , stageBackgroundTextures()
    , hasStageBackground(false)
    , hasInfoFont(false)
    , hasSpellTitleFont(false)
    , hasInfoTexture(false)
    , highScore(0)
    , score(0)
    , grazeCount(0)
    , pointCount(0)
    , nextPointTargetIndex(0)
    , itemBorderIntroTime(ItemBorderIntroDuration)
    , stageTime(0.0f)
    , bossPhaseTime(0.0f)
    , bossPhaseTimeLimit(50.0f)
    , bossPhaseDelayTimer(0.0f)
    , secondSpellKnifeTimer(0.0f)
    , fourthSpellAttackTimer(0.0f)
    , spellResultTimer(0.0f)
    , bossStartConfirmTimer(10.0f)
    , gameClearTimer(0.0f)
    , spellBonusValue(0)
    , spellResultScore(0)
    , clearBonusValue(0)
    , nextStageEventIndex(0)
    , currentBossPhaseIndex(0)
    , lastSpellPatternStage(0)
    , stageOneYinYangSpawnCount(0)
    , fourthSpellAttackIndex(0)
    , bossPhaseActive(false)
    , bossBattleFinished(false)
    , spellBonusFailed(false)
    , bombWasActiveLastFrame(false)
    , timeoutWarningSecond(-1)
    , bossStartConfirmationActive(true)
    , gameClearActive(false)
    , spellResultText()
{
    GameSettings::BossMusicActive = false;
    // 左侧为战斗区域，右侧为分数、残机等信息区域。
    playArea.setPosition({ Constants::PlayAreaLeft, Constants::PlayAreaTop });
    playArea.setFillColor(sf::Color(16, 18, 30));
    playArea.setOutlineColor(sf::Color(80, 92, 130));
    playArea.setOutlineThickness(2.0f);

    sidePanel.setPosition({ Constants::PlayAreaLeft + Constants::PlayAreaWidth + Constants::PlayAreaLeft, 0.0f });
    sidePanel.setFillColor(sf::Color(24, 24, 34));

    hasInfoFont = infoFont.openFromFile("C:/Windows/Fonts/consola.ttf");

    if (!hasInfoFont)
    {
        hasInfoFont = infoFont.openFromFile("C:/Windows/Fonts/arial.ttf");
    }

    hasSpellTitleFont = spellTitleFont.openFromFile("C:/Windows/Fonts/msyh.ttc");

    if (!hasSpellTitleFont)
    {
        hasSpellTitleFont = spellTitleFont.openFromFile("C:/Windows/Fonts/simhei.ttf");
    }

    loadInfoTexture();
    loadStageBackgroundTextures();
    highScore = SaveData::data().highScore;

    BulletEmitterConfig emitterConfig;
    emitterConfig.type = BulletType::SmallOrb;
    emitterConfig.colorIndex = 2;
    emitterConfig.bulletCount = 6;
    emitterConfig.directionDegrees = 0.0f;
    emitterConfig.angleStepDegrees = 11.0f;
    emitterConfig.bulletSpeed = 240.0f;
    emitterConfig.fireInterval = 1.25f;
    emitterConfig.visualScale = 2.0f;
    emitterConfig.aimAtTarget = true;
    emitterConfig.alignBulletToVelocity = true;
    largeFairyEmitter.setConfig(emitterConfig);
    largeFairyEmitter.bindTo([this]()
    {
        return largeFairy.position();
    });
    largeFairyEmitter.setEnabled(false);

    largeFairies.reserve(16);
    bossPhases.reserve(9);
    bossEmitters.reserve(8);
    smallFairies.reserve(48);
    wispEnemies.reserve(64);
    yinYangEnemies.reserve(32);
    stageEmitters.reserve(160);
    freeStageEmitters.reserve(64);
    fourthNonLaserBursts.reserve(160);
    fourthSpellBoundaryBursts.reserve(80);
    fourthSpellFixedBullets.reserve(96);
    fourthSpellMovingOrbs.reserve(128);
    fourthSpellBloomSources.reserve(32);

    setupBossPhases();
    if (GameSettings::DevStartAtBoss)
    {
        startBossPhase(0);
    }
    else
    {
        bossStartConfirmationActive = false;
        bossPhaseActive = false;
        GameSettings::BossMusicActive = false;
    }
}

std::optional<StateID> PlayState::handleEvent(const sf::Event& event)
{
    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == sf::Keyboard::Key::Escape)
        {
            return StateID::Pause;
        }

        if (key->code == sf::Keyboard::Key::X)
        {
            // 仅在 Bomb 未发动且仍有库存时消耗一颗星并触发。
            if (!player.isRespawning()
                && !playerBomb.isActive()
                && player.consumeBomb())
            {
                SoundManager::play(SoundEffect::BombUse);
                playerBomb.activate(player);
            }
        }

        if (key->code == sf::Keyboard::Key::F1)
        {
            GameSettings::DevStartAtBoss = !GameSettings::DevStartAtBoss;
            SoundManager::play(SoundEffect::Select);
        }

        if (key->code == sf::Keyboard::Key::F2)
        {
            GameSettings::DevPlayerInvincible = !GameSettings::DevPlayerInvincible;
            SoundManager::play(SoundEffect::Select);
        }

        if (key->code == sf::Keyboard::Key::F3)
        {
            forceGameClear();
        }
    }

    return std::nullopt;
}

std::optional<StateID> PlayState::update(float dt)
{
    if (gameClearActive)
    {
        if (spellResultTimer > 0.0f)
        {
            spellResultTimer = std::max(0.0f, spellResultTimer - dt);
        }
        else if (gameClearTimer < 0.0f)
        {
            gameClearTimer = 4.0f;
        }
        else
        {
            gameClearTimer = std::max(0.0f, gameClearTimer - dt);
        }
        player.update(dt, true);
        playerBomb.update(dt, player);
        playerWeapon.setForceOptionsHidden(true);
        playerWeapon.update(dt, player, true);
        const std::uint32_t gainedScore = greenPointManager.update(
            dt,
            !player.isWaitingToRespawn(),
            player.position());
        if (gainedScore > 0)
        {
            score = std::min<std::uint32_t>(999999999u, score + gainedScore);
            updateHighScore();
            SoundManager::play(SoundEffect::Item, 0.04f);
        }
        const BluePointManager::CollectionResult blueResult = bluePointManager.update(
            dt,
            !player.isWaitingToRespawn(),
            player.hitboxCenter(),
            true,
            false);
        if (blueResult.score > 0)
        {
            score = std::min<std::uint32_t>(999999999u, score + blueResult.score);
            updateHighScore();
            pointCount += blueResult.pointCount;
            SoundManager::play(SoundEffect::Item, 0.04f);
        }
        breakEffects.update(dt);
        if (gameClearTimer == 0.0f)
        {
            GameSettings::BossMusicActive = false;
            return StateID::Ending;
        }
        return std::nullopt;
    }

    if (itemBorderIntroTime > 0.0f)
    {
        itemBorderIntroTime = std::max(0.0f, itemBorderIntroTime - dt);
    }
    else
    {
        // 收点线开局提示结束后才启动道中计时，避免第一波敌人被提示线遮挡。
        stageTime += dt;
        spawnStageEvents();
    }

    player.update(dt, playerBomb.isActive());
    playerBomb.update(dt, player);
    if (bossPhaseActive)
    {
        bossEnemy.update(dt);
    }
    updateBossBattle(dt);

    for (auto& fairy : largeFairies)
    {
        fairy.update(dt);
    }

    for (auto& fairy : smallFairies)
    {
        fairy.update(dt);
    }

    for (auto& wisp : wispEnemies)
    {
        wisp.update(dt);
    }

    for (auto& yinYang : yinYangEnemies)
    {
        yinYang.update(dt);
    }

    breakEffects.update(dt);
    updateBossEmitters(dt);
    updateStageEmitters(dt);
    updateFreeStageEmitters(dt);
    updateFourthSpellFixedBullets(dt);
    updateFourthSpellMovingOrbs(dt);
    updateFourthSpellBloomSources(dt);

    if (checkPlayerEnemyCollision())
    {
        return handlePlayerHit();
    }

    const std::uint32_t grazedBullets = updateGraze();
    if (grazedBullets > 0)
    {
        grazeCount += grazedBullets;
        score = std::min<std::uint32_t>(
            999999999u,
            score + grazedBullets * GrazeScoreValue);
        updateHighScore();
    }

    for (const auto& stageEmitter : stageEmitters)
    {
        if (stageEmitter.emitter.collidesWithCircle(
            player.hitboxCenter(),
            player.hitboxRadius()))
        {
            return handlePlayerHit();
        }
    }
    for (const auto& freeEmitter : freeStageEmitters)
    {
        if (freeEmitter.emitter.collidesWithCircle(
            player.hitboxCenter(),
            player.hitboxRadius()))
        {
            return handlePlayerHit();
        }
    }
    for (const auto& bossEmitter : bossEmitters)
    {
        if (bossEmitter.emitter.collidesWithCircle(
            player.hitboxCenter(),
            player.hitboxRadius()))
        {
            return handlePlayerHit();
        }
    }
    for (const FourthSpellFixedBullet& fixedBullet : fourthSpellFixedBullets)
    {
        if (fixedBullet.visible
            && fixedBullet.bullet.collidesWithCircle(player.hitboxCenter(), player.hitboxRadius()))
        {
            return handlePlayerHit();
        }
    }
    for (const FourthSpellMovingOrb& orb : fourthSpellMovingOrbs)
    {
        if (orb.bullet.collidesWithCircle(player.hitboxCenter(), player.hitboxRadius()))
        {
            return handlePlayerHit();
        }
    }
    for (const FourthSpellBloomSource& source : fourthSpellBloomSources)
    {
        if (source.marker.collidesWithCircle(player.hitboxCenter(), player.hitboxRadius()))
        {
            return handlePlayerHit();
        }
    }

    const bool bossLaserTarget = bossEnemy.isAttackable();
    const std::optional laserTarget = bossLaserTarget
        ? std::nullopt
        : firstAttackableStageEnemy();
    if (bossLaserTarget)
    {
        playerWeapon.setLaserTarget(
            bossEnemy.position(),
            bossEnemy.hitRadius());
    }
    else if (laserTarget)
    {
        float targetRadius = 0.0f;
        if (laserTarget->first == StageEnemyKind::LargeFairy)
        {
            targetRadius = largeFairies[laserTarget->second].hitRadius();
        }
        else if (laserTarget->first == StageEnemyKind::SmallFairy)
        {
            targetRadius = smallFairies[laserTarget->second].hitRadius();
        }
        else if (laserTarget->first == StageEnemyKind::Wisp)
        {
            targetRadius = wispEnemies[laserTarget->second].hitRadius();
        }
        else
        {
            targetRadius = yinYangEnemies[laserTarget->second].hitRadius();
        }

        playerWeapon.setLaserTarget(
            stageEnemyPosition(laserTarget->first, laserTarget->second),
            targetRadius);
    }
    else
    {
        playerWeapon.setLaserTarget({ -10000.0f, -10000.0f }, 0.0f);
    }
    playerWeapon.setForceOptionsHidden(false);
    playerWeapon.update(
        dt,
        player,
        playerBomb.isActive()
            || player.isRespawning()
            || bossStartConfirmationActive
            || bossBattleFinished);

    if (playerBomb.isActive())
    {
        // Bomb 只消除波束判定范围内的敌弹，被消除的敌弹转为绿点。
        clearEnemyBulletsHitByBomb();
    }

    const std::uint32_t gainedScore = greenPointManager.update(
        dt,
        !player.isWaitingToRespawn(),
        player.position());
    if (gainedScore > 0)
    {
        SoundManager::play(SoundEffect::Item, 0.04f);
    }
    score = std::min<std::uint32_t>(999999999u, score + gainedScore);
    updateHighScore();

    const bool playerPresent = !player.isRespawning();
    const bool playerTouchesCollectionLine = playerPresent
        && player.hitboxCenter().y <= CollectionBorderY;
    const bool bombCollectsBluePoints = playerPresent && playerBomb.isActive();
    const bool bluePointAutoCollectActive = playerTouchesCollectionLine
        || bombCollectsBluePoints;
    const BluePointManager::CollectionResult blueResult = bluePointManager.update(
        dt,
        playerPresent,
        player.position(),
        bluePointAutoCollectActive,
        bluePointAutoCollectActive);
    score = std::min<std::uint32_t>(999999999u, score + blueResult.score);
    if (blueResult.pointCount > 0)
    {
        SoundManager::play(SoundEffect::Item, 0.04f);
    }
    addPointItems(blueResult.pointCount);
    updateHighScore();

    if (bossLaserTarget && playerWeapon.isLaserHittingTarget())
    {
        damageBoss(LaserFrameDamage);
    }
    else if (laserTarget && playerWeapon.isLaserHittingTarget())
    {
        damageStageEnemy(laserTarget->first, laserTarget->second, LaserFrameDamage);
    }

    if (bossEnemy.isAttackable()
        && playerBomb.hitsCircle(
            bossEnemy.position(),
            bossEnemy.hitRadius()))
    {
        damageBoss(BombFrameDamage);
    }

    for (std::size_t i = 0; i < largeFairies.size(); ++i)
    {
        if (largeFairies[i].isAttackable()
            && playerBomb.hitsCircle(
                largeFairies[i].position(),
                largeFairies[i].hitRadius()))
        {
            damageLargeFairy(i, BombFrameDamage);
        }
    }

    for (std::size_t i = 0; i < smallFairies.size(); ++i)
    {
        if (smallFairies[i].isAttackable()
            && playerBomb.hitsCircle(
                smallFairies[i].position(),
                smallFairies[i].hitRadius()))
        {
            damageSmallFairy(i, BombFrameDamage);
        }
    }

    for (std::size_t i = 0; i < yinYangEnemies.size(); ++i)
    {
        if (yinYangEnemies[i].isAttackable()
            && playerBomb.hitsCircle(
                yinYangEnemies[i].position(),
                yinYangEnemies[i].hitRadius()))
        {
            damageYinYangEnemy(i, BombFrameDamage);
        }
    }

    for (std::size_t i = 0; i < wispEnemies.size(); ++i)
    {
        if (wispEnemies[i].isAttackable()
            && playerBomb.hitsCircle(
                wispEnemies[i].position(),
                wispEnemies[i].hitRadius()))
        {
            damageWispEnemy(i, BombFrameDamage);
        }
    }

    // 检查自机子弹与敌人的圆形碰撞。
    for (std::size_t i = 0; i < playerWeapon.projectileCount(); ++i)
    {
        bool projectileHit = false;
        const float projectileDamage = playerWeapon.projectileDamage(i);

        if (bossEnemy.isAttackable()
            && Collision::circleCircle(
                playerWeapon.projectilePosition(i),
                playerWeapon.projectileRadius(i),
                bossEnemy.position(),
                bossEnemy.hitRadius()))
        {
            playerWeapon.registerProjectileHit(i);
            damageBoss(projectileDamage);
            projectileHit = true;
        }

        if (projectileHit)
        {
            continue;
        }

        for (std::size_t enemyIndex = 0; enemyIndex < largeFairies.size(); ++enemyIndex)
        {
            if (largeFairies[enemyIndex].isAttackable()
                && Collision::circleCircle(
                    playerWeapon.projectilePosition(i),
                    playerWeapon.projectileRadius(i),
                    largeFairies[enemyIndex].position(),
                    largeFairies[enemyIndex].hitRadius()))
            {
                playerWeapon.registerProjectileHit(i);
                damageLargeFairy(enemyIndex, projectileDamage);
                projectileHit = true;
                break;
            }
        }

        if (projectileHit)
        {
            continue;
        }

        for (std::size_t enemyIndex = 0; enemyIndex < smallFairies.size(); ++enemyIndex)
        {
            if (smallFairies[enemyIndex].isAttackable()
                && Collision::circleCircle(
                    playerWeapon.projectilePosition(i),
                    playerWeapon.projectileRadius(i),
                    smallFairies[enemyIndex].position(),
                    smallFairies[enemyIndex].hitRadius()))
            {
                playerWeapon.registerProjectileHit(i);
                damageSmallFairy(enemyIndex, projectileDamage);
                projectileHit = true;
                break;
            }
        }

        if (projectileHit)
        {
            continue;
        }

        for (std::size_t enemyIndex = 0; enemyIndex < yinYangEnemies.size(); ++enemyIndex)
        {
            if (yinYangEnemies[enemyIndex].isAttackable()
                && Collision::circleCircle(
                    playerWeapon.projectilePosition(i),
                    playerWeapon.projectileRadius(i),
                    yinYangEnemies[enemyIndex].position(),
                    yinYangEnemies[enemyIndex].hitRadius()))
            {
                playerWeapon.registerProjectileHit(i);
                damageYinYangEnemy(enemyIndex, projectileDamage);
                projectileHit = true;
                break;
            }
        }

        if (projectileHit)
        {
            continue;
        }

        for (std::size_t enemyIndex = 0; enemyIndex < wispEnemies.size(); ++enemyIndex)
        {
            if (wispEnemies[enemyIndex].isAttackable()
                && Collision::circleCircle(
                    playerWeapon.projectilePosition(i),
                    playerWeapon.projectileRadius(i),
                    wispEnemies[enemyIndex].position(),
                    wispEnemies[enemyIndex].hitRadius()))
            {
                playerWeapon.registerProjectileHit(i);
                damageWispEnemy(enemyIndex, projectileDamage);
                break;
            }
        }
    }

    return std::nullopt;
}

void PlayState::render(sf::RenderWindow& window)
{
    window.clear(sf::Color(8, 10, 18));
    window.draw(playArea);
    renderStageBackground(window);
    window.draw(sidePanel);
    renderCollectionBorderLine(window);
    if (bossPhaseActive)
    {
        bossEnemy.render(window);
    }
    for (const auto& fairy : largeFairies)
    {
        fairy.render(window);
    }
    for (const auto& fairy : smallFairies)
    {
        fairy.render(window);
    }
    for (const auto& wisp : wispEnemies)
    {
        wisp.render(window);
    }
    for (const auto& yinYang : yinYangEnemies)
    {
        yinYang.render(window);
    }
    playerBomb.render(window);
    playerWeapon.render(window);
    greenPointManager.render(window);
    bluePointManager.render(window);
    // 自机本体压在敌弹下方，避免近距离弹幕被角色身体遮住。
    player.renderBody(window);
    renderFourthSpellFixedBullets(window);
    renderFourthSpellMovingOrbs(window);
    renderFourthSpellBloomSources(window);
    renderBossEmitters(window);
    renderStageEmitters(window);
    renderFreeStageEmitters(window);
    breakEffects.render(window);
    player.renderHitbox(window);
    playerWeapon.renderForeground(window);
    renderBossHud(window);
    renderBossStartPrompt(window);
    renderGameClearOverlay(window);
    renderInfoPanel(window);

    if (hasInfoFont)
    {
        std::ostringstream stream;
        stream << "FPS " << std::fixed << std::setprecision(1) << GameMetrics::FramesPerSecond;

        sf::Text fpsText(infoFont, stream.str(), 22);
        fpsText.setPosition({ Constants::WindowWidth - 132.0f, Constants::WindowHeight - 38.0f });
        fpsText.setFillColor(sf::Color(220, 224, 232));
        window.draw(fpsText);
    }
}

void PlayState::renderCollectionBorderLine(sf::RenderWindow& window) const
{
    if (!hasInfoFont || itemBorderIntroTime <= 0.0f)
    {
        return;
    }

    const float blink = 0.5f + 0.5f * std::sin(itemBorderIntroTime * 22.0f);
    const std::uint8_t alpha = static_cast<std::uint8_t>(95.0f + blink * 150.0f);

    sf::RectangleShape line({ Constants::PlayAreaWidth, 3.0f });
    line.setPosition({ Constants::PlayAreaLeft, CollectionBorderY });
    line.setFillColor(sf::Color(115, 210, 255, alpha));
    window.draw(line);

    sf::Text label(infoFont, "Item Get Border Line!", 26);
    label.setOrigin({ label.getLocalBounds().size.x * 0.5f, 0.0f });
    label.setPosition({
        Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
        CollectionBorderY - 34.0f
    });
    label.setFillColor(sf::Color(220, 245, 255, alpha));
    label.setOutlineColor(sf::Color(15, 45, 75, alpha));
    label.setOutlineThickness(3.0f);
    window.draw(label);
}

void PlayState::renderBossStartPrompt(sf::RenderWindow& window) const
{
    if (!hasInfoFont || !bossStartConfirmationActive || !bossEnemy.isPresent())
    {
        return;
    }

    const sf::Vector2f center = {
        Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
        Constants::PlayAreaTop + Constants::PlayAreaHeight * 0.52f
    };

    sf::Text title(infoFont, "Press Z to Start Boss Battle", 28);
    title.setOrigin({ title.getLocalBounds().size.x * 0.5f, 0.0f });
    title.setPosition({ center.x, center.y - 26.0f });
    title.setFillColor(sf::Color(245, 250, 255));
    title.setOutlineColor(sf::Color(24, 28, 60));
    title.setOutlineThickness(3.0f);
    window.draw(title);

}

void PlayState::renderGameClearOverlay(sf::RenderWindow& window) const
{
    if (!hasInfoFont || !gameClearActive || gameClearTimer < 0.0f)
    {
        return;
    }

    const sf::Vector2f center = {
        Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
        Constants::PlayAreaTop + 104.0f
    };

    sf::Text clearText(infoFont, "Game Clear", 38);
    clearText.setOrigin({ clearText.getLocalBounds().size.x * 0.5f, 0.0f });
    clearText.setPosition({ center.x, center.y });
    clearText.setFillColor(sf::Color(255, 242, 180));
    clearText.setOutlineColor(sf::Color(35, 30, 50));
    clearText.setOutlineThickness(3.0f);
    window.draw(clearText);

    sf::Text bonusLabel(infoFont, "Clear Bonus", 28);
    bonusLabel.setOrigin({ bonusLabel.getLocalBounds().size.x * 0.5f, 0.0f });
    bonusLabel.setPosition({ center.x, center.y + 48.0f });
    bonusLabel.setFillColor(sf::Color(255, 245, 210));
    bonusLabel.setOutlineColor(sf::Color(35, 30, 50));
    bonusLabel.setOutlineThickness(2.0f);
    window.draw(bonusLabel);

    sf::Text bonusValue(infoFont, std::to_string(clearBonusValue), 27);
    bonusValue.setOrigin({ bonusValue.getLocalBounds().size.x * 0.5f, 0.0f });
    bonusValue.setPosition({ center.x, center.y + 84.0f });
    bonusValue.setFillColor(sf::Color(255, 245, 210));
    bonusValue.setOutlineColor(sf::Color(35, 30, 50));
    bonusValue.setOutlineThickness(2.0f);
    window.draw(bonusValue);
}

void PlayState::spawnStageEvents()
{
    if (bossPhaseActive || bossBattleFinished)
    {
        return;
    }

#if 0
    return;
#elif 1
    struct StageEvent
    {
        enum class Kind
        {
            St1Fairy,
            St1Butterfly,
            St2Circle,
            St2Spiral,
            St3Wisp,
            St4Spawn,
            St4Reward
        };

        float time;
        Kind kind;
        sf::Vector2f position;
        bool fromLeft;
        std::size_t colorIndex;
        float spinSpeed;
    };

    constexpr float GapDuration = 1.0f;
    constexpr float StageTwoDuration = 29.0f;
    constexpr float StageThreeDuration = 23.0f;
    constexpr float StageFourStartDelay = 0.80f;
    constexpr float StageFourWaitDuration = 30.0f;
    constexpr float StageFourEmitterDuration = 32.40f;
    const float stageOneStart = 0.0f;
    const float stageTwoStart = StageOneSecondEnd + GapDuration;
    const float stageThreeStart = stageTwoStart + StageTwoDuration + GapDuration;
    const float stageFourStart = stageThreeStart + StageThreeDuration + GapDuration;
    const float centerX = Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f;

    const float stageOneTime = stageTime - stageOneStart;
    const sf::Vector2f stageOneYinYangPosition = {
        centerX,
        Constants::PlayAreaTop + 135.0f
    };
    if (stageOneTime >= 0.80f && stageOneTime < StageOneFirstEnd - 0.50f)
    {
        const bool hasActiveYinYang = std::any_of(
            yinYangEnemies.begin(),
            yinYangEnemies.end(),
            [](const YinYangEnemy& enemy)
            {
                return enemy.isActive();
            });

        if (!hasActiveYinYang)
        {
            const std::size_t yinYangIndex = yinYangEnemies.size();
            const float lifeDuration = std::max(0.1f, StageOneFirstEnd - stageOneTime);
            yinYangEnemies.emplace_back(2, stageOneYinYangPosition, 0.0f, lifeDuration);
            yinYangEnemies.back().setInvincibleDuration(3.0f);

            BulletEmitterConfig config = fixedConfig(
                BulletType::MediumOrb,
                6,
                20,
                180.0f,
                360.0f / 20.0f,
                390.0f,
                0.24f,
                1.05f);
            config.alignBulletToVelocity = false;
            config.directionStepPerFireDegrees = 4.0f;

            addStageEmitter(
                StageEnemyKind::YinYang,
                yinYangIndex,
                config,
                lifeDuration);
        }
    }

    std::vector<StageEvent> events;
    events.reserve(128);
    auto pushEvent = [&events](
        float time,
        StageEvent::Kind kind,
        sf::Vector2f position = { 0.0f, 0.0f },
        bool fromLeft = true,
        std::size_t colorIndex = 0,
        float spinSpeed = 0.0f)
    {
        events.push_back({ time, kind, position, fromLeft, colorIndex, spinSpeed });
    };

    const float st1TopY = Constants::PlayAreaTop + 135.0f;
    const float st1FairyLeftX = Constants::PlayAreaLeft + 150.0f;
    const float st1FairyRightX = Constants::PlayAreaLeft + Constants::PlayAreaWidth - 150.0f;
    const std::array<float, 4> st1FairyY = {
        st1TopY - 36.0f,
        st1TopY + 12.0f,
        st1TopY + 60.0f,
        st1TopY + 108.0f
    };
    constexpr float St1FairyStartTime = 1.30f;
    constexpr float St1FairySpacing = 0.40f;
    constexpr int St1FairyCount = 34;
    for (int i = 0; i < St1FairyCount; ++i)
    {
        const bool fromLeft = i % 2 == 0;
        pushEvent(
            stageOneStart + St1FairyStartTime + static_cast<float>(i) * St1FairySpacing,
            StageEvent::Kind::St1Fairy,
            {
                fromLeft ? st1FairyRightX : st1FairyLeftX,
                st1FairyY[static_cast<std::size_t>(i) % st1FairyY.size()]
            },
            fromLeft,
            static_cast<std::size_t>(i) % 4);
    }

    const std::array<sf::Vector2f, 3> st1ButterflyPositions = {
        sf::Vector2f{ centerX, Constants::PlayAreaTop + 245.0f },
        sf::Vector2f{ centerX - 170.0f, Constants::PlayAreaTop + 230.0f },
        sf::Vector2f{ centerX + 170.0f, Constants::PlayAreaTop + 230.0f }
    };
    for (std::size_t i = 0; i < st1ButterflyPositions.size(); ++i)
    {
        const float butterflyTime = i == 0
            ? StageOneSecondStart + 1.60f
            : StageOneSecondStart + 7.60f;
        pushEvent(
            stageOneStart + butterflyTime,
            StageEvent::Kind::St1Butterfly,
            st1ButterflyPositions[i],
            true,
            i);
    }

    const float st2TopY = Constants::PlayAreaTop + 132.0f;
    const float st2InnerTopY = Constants::PlayAreaTop + 96.0f;
    const float st2MiddleY = Constants::PlayAreaTop + 170.0f;
    const float st2LowerY = Constants::PlayAreaTop + 258.0f;
    constexpr float St2LeaveStartTime = 12.2f;
    constexpr float St2SpiralFirstStartTime = St2LeaveStartTime + 2.5f;
    constexpr float St2SpiralSecondStartTime = St2SpiralFirstStartTime + 8.0f;
    const float st2SpiralY = Constants::PlayAreaTop + 150.0f;
    const float st2SpiralUpperY = Constants::PlayAreaTop + 96.0f;
    pushEvent(stageTwoStart + 0.80f, StageEvent::Kind::St2Circle, { centerX - 220.0f, st2TopY });
    pushEvent(stageTwoStart + 0.80f, StageEvent::Kind::St2Circle, { centerX + 220.0f, st2TopY });
    pushEvent(stageTwoStart + 3.00f, StageEvent::Kind::St2Circle, { centerX - 132.0f, st2InnerTopY });
    pushEvent(stageTwoStart + 3.00f, StageEvent::Kind::St2Circle, { centerX + 132.0f, st2InnerTopY });
    pushEvent(stageTwoStart + 5.20f, StageEvent::Kind::St2Circle, { centerX - 72.0f, st2MiddleY });
    pushEvent(stageTwoStart + 5.20f, StageEvent::Kind::St2Circle, { centerX + 72.0f, st2MiddleY });
    pushEvent(stageTwoStart + 7.40f, StageEvent::Kind::St2Circle, { centerX, st2LowerY });
    pushEvent(stageTwoStart + St2SpiralFirstStartTime, StageEvent::Kind::St2Spiral, { centerX - 270.0f, st2SpiralY }, true, 0, 7.0f);
    pushEvent(stageTwoStart + St2SpiralFirstStartTime, StageEvent::Kind::St2Spiral, { centerX + 270.0f, st2SpiralY }, true, 0, -7.0f);
    pushEvent(stageTwoStart + St2SpiralSecondStartTime, StageEvent::Kind::St2Spiral, { centerX - 270.0f, st2SpiralY }, true, 0, 7.0f);
    pushEvent(stageTwoStart + St2SpiralSecondStartTime, StageEvent::Kind::St2Spiral, { centerX + 270.0f, st2SpiralY }, true, 0, -7.0f);
    pushEvent(stageTwoStart + St2SpiralSecondStartTime, StageEvent::Kind::St2Spiral, { centerX - 125.0f, st2SpiralUpperY }, true, 0, 7.0f);
    pushEvent(stageTwoStart + St2SpiralSecondStartTime, StageEvent::Kind::St2Spiral, { centerX + 125.0f, st2SpiralUpperY }, true, 0, -7.0f);

    const float st3LeftX = Constants::PlayAreaLeft + 95.0f;
    const float st3RightX = Constants::PlayAreaLeft + Constants::PlayAreaWidth - 95.0f;
    const std::array<float, 3> st3LaneY = {
        Constants::PlayAreaTop + 170.0f,
        Constants::PlayAreaTop + 275.0f,
        Constants::PlayAreaTop + 380.0f
    };
    const std::array<std::array<std::size_t, 2>, 3> st3LanePairs = {
        std::array<std::size_t, 2>{ 0, 1 },
        std::array<std::size_t, 2>{ 1, 2 },
        std::array<std::size_t, 2>{ 0, 2 }
    };
    float st3Time = stageThreeStart + 0.80f;
    for (int cycle = 0; cycle < 4; ++cycle)
    {
        for (int i = 0; i < 3; ++i)
        {
            const auto& pair = st3LanePairs[static_cast<std::size_t>((i + cycle) % st3LanePairs.size())];
            for (std::size_t j = 0; j < pair.size(); ++j)
            {
                pushEvent(
                    st3Time,
                    StageEvent::Kind::St3Wisp,
                    { st3LeftX, st3LaneY[pair[j]] },
                    true,
                    static_cast<std::size_t>((cycle + i + j) % 4));
            }
            st3Time += 0.65f;
        }

        st3Time += 0.65f;

        for (int i = 0; i < 3; ++i)
        {
            const auto& pair = st3LanePairs[static_cast<std::size_t>((i + cycle) % st3LanePairs.size())];
            for (std::size_t j = 0; j < pair.size(); ++j)
            {
                pushEvent(
                    st3Time,
                    StageEvent::Kind::St3Wisp,
                    { st3RightX, st3LaneY[pair[j]] },
                    true,
                    static_cast<std::size_t>((cycle + i + j + 1) % 4));
            }
            st3Time += 0.65f;
        }

        st3Time += 0.85f;
    }

    pushEvent(stageFourStart + StageFourStartDelay, StageEvent::Kind::St4Spawn);
    pushEvent(stageFourStart + StageFourStartDelay + StageFourEmitterDuration, StageEvent::Kind::St4Reward);

    std::sort(events.begin(), events.end(),
        [](const StageEvent& lhs, const StageEvent& rhs)
        {
            return lhs.time < rhs.time;
        });

    while (nextStageEventIndex < events.size()
           && stageTime >= events[nextStageEventIndex].time)
    {
        const StageEvent& event = events[nextStageEventIndex];

        if (event.kind == StageEvent::Kind::St1Fairy)
        {
            const std::size_t fairyIndex = smallFairies.size();
            smallFairies.emplace_back(event.colorIndex, event.position, 0.10f, event.fromLeft);

            BulletEmitterConfig config = aimedConfig(
                BulletType::SmallOrb,
                6,
                1,
                0.0f,
                430.0f,
                1.05f,
                1.55f);
            config.alignBulletToVelocity = false;

            addStageEmitter(StageEnemyKind::SmallFairy, fairyIndex, config, 5.4f);
        }
        else if (event.kind == StageEvent::Kind::St1Butterfly)
        {
            const std::size_t butterflyIndex = largeFairies.size();
            largeFairies.emplace_back(event.position, 0.0f, 7.00f);

            BulletEmitterConfig outerConfig = fixedConfig(
                BulletType::MediumOrb,
                6,
                12,
                0.0f,
                360.0f / 12.0f,
                255.0f,
                0.16f,
                1.05f);
            outerConfig.alignBulletToVelocity = false;
            outerConfig.directionStepPerFireDegrees = 11.0f;
            addStageEmitter(StageEnemyKind::LargeFairy, butterflyIndex, outerConfig, 7.10f);

            BulletEmitterConfig innerConfig = fixedConfig(
                BulletType::MediumOrb,
                10,
                12,
                360.0f / 24.0f,
                360.0f / 12.0f,
                185.0f,
                0.16f,
                0.92f);
            innerConfig.alignBulletToVelocity = false;
            innerConfig.directionStepPerFireDegrees = -8.0f;
            addStageEmitter(StageEnemyKind::LargeFairy, butterflyIndex, innerConfig, 7.10f);
        }
        else if (event.kind == StageEvent::Kind::St2Circle
                 || event.kind == StageEvent::Kind::St2Spiral)
        {
            const float localTime = event.time - stageTwoStart;
            const bool circle = event.kind == StageEvent::Kind::St2Circle;
            const float lifeDuration = circle
                ? std::max(1.0f, St2LeaveStartTime - localTime)
                : 5.0f;
            const std::size_t yinYangIndex = yinYangEnemies.size();
            yinYangEnemies.emplace_back(2, event.position, 0.0f, lifeDuration, true);

            if (circle)
            {
                BulletEmitterConfig config = fixedConfig(
                    BulletType::Rice,
                    6,
                    120,
                    180.0f,
                    360.0f / 120.0f,
                    840.0f,
                    1.05f,
                    1.65f);
                config.bulletDeceleration = 600.0f;
                config.bulletSpeedFloor = 105.0f;
                config.maxFireCount = 4;
                config.alignBulletToVelocity = true;
                config.randomizeDirection = true;
                config.randomDirectionSpreadDegrees = 360.0f;

                addStageEmitter(StageEnemyKind::YinYang, yinYangIndex, config, 3.20f);
            }
            else
            {
                const float spiralFireInterval = localTime >= St2SpiralSecondStartTime
                    ? 0.036f
                    : 0.020f;
                BulletEmitterConfig config = fixedConfig(
                    BulletType::Rice,
                    6,
                    5,
                    180.0f,
                    72.0f,
                    300.0f,
                    spiralFireInterval,
                    1.55f);
                config.alignBulletToVelocity = true;
                config.directionStepPerFireDegrees = event.spinSpeed;

                addStageEmitter(StageEnemyKind::YinYang, yinYangIndex, config, 5.0f);
            }
        }
        else if (event.kind == StageEvent::Kind::St3Wisp)
        {
            const std::size_t wispIndex = wispEnemies.size();
            wispEnemies.emplace_back(event.colorIndex, event.position, 0.0f, 1.85f);

            BulletEmitterConfig config = fixedConfig(
                BulletType::MediumOrb,
                6,
                15,
                180.0f,
                360.0f / 15.0f,
                430.0f,
                0.38f,
                1.15f);
            config.maxFireCount = 2;
            config.alignBulletToVelocity = false;
            config.randomizeDirection = true;
            config.randomDirectionSpreadDegrees = 360.0f;
            config.randomBulletJitterDegrees = 28.0f;

            addStageEmitter(StageEnemyKind::Wisp, wispIndex, config, 1.10f);
        }
        else if (event.kind == StageEvent::Kind::St4Spawn)
        {
            const sf::Vector2f butterflyPosition = {
                centerX,
                Constants::PlayAreaTop + 430.0f
            };
            const std::size_t butterflyIndex = largeFairies.size();
            largeFairies.emplace_back(butterflyPosition, 0.0f, StageFourWaitDuration);
            largeFairies.back().setInvincibleDuration(20.0f);

            BulletEmitterConfig config = fixedConfig(
                BulletType::Rice,
                3,
                5,
                0.0f,
                360.0f / 5.0f,
                265.0f,
                Constants::FixedDeltaTime * 2.0f,
                1.45f);

            addStageEmitter(
                StageEnemyKind::LargeFairy,
                butterflyIndex,
                config,
                StageFourEmitterDuration,
                12.0f,
                42.0f);
        }
        else
        {
            player.addBomb();
        }

        ++nextStageEventIndex;
    }

    const float stageEndTime = stageFourStart
        + StageFourStartDelay
        + StageFourEmitterDuration
        + 3.0f;
    if (nextStageEventIndex >= events.size() && stageTime >= stageEndTime)
    {
        clearStageActorsAndBullets();
        startBossPhase(0);
    }
#else
#if 0
    struct StageEvent
    {
        enum class Pattern
        {
            Circle,
            Spiral
        };

        float time;
        sf::Vector2f position;
        Pattern pattern;
        float spinSpeed;
    };

    const float centerX = Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f;
    const float topY = Constants::PlayAreaTop + 132.0f;
    const float innerTopY = Constants::PlayAreaTop + 96.0f;
    const float middleY = Constants::PlayAreaTop + 170.0f;
    const float lowerY = Constants::PlayAreaTop + 258.0f;
    const float leaveStartTime = 12.2f;
    const float spiralFirstStartTime = leaveStartTime + 2.5f;
    const float spiralSecondStartTime = spiralFirstStartTime + 8.0f;
    const float spiralY = Constants::PlayAreaTop + 150.0f;
    const float spiralUpperY = Constants::PlayAreaTop + 96.0f;

    const std::array<StageEvent, 13> events = {
        // st2：四轮蓝阴阳玉交相显现，每颗原地发 120 发整圆蓝米弹。
        StageEvent{ 0.80f, { centerX - 220.0f, topY }, StageEvent::Pattern::Circle, 0.0f },
        StageEvent{ 0.80f, { centerX + 220.0f, topY }, StageEvent::Pattern::Circle, 0.0f },
        StageEvent{ 3.00f, { centerX - 132.0f, innerTopY }, StageEvent::Pattern::Circle, 0.0f },
        StageEvent{ 3.00f, { centerX + 132.0f, innerTopY }, StageEvent::Pattern::Circle, 0.0f },
        StageEvent{ 5.20f, { centerX - 72.0f, middleY }, StageEvent::Pattern::Circle, 0.0f },
        StageEvent{ 5.20f, { centerX + 72.0f, middleY }, StageEvent::Pattern::Circle, 0.0f },
        StageEvent{ 7.40f, { centerX, lowerY }, StageEvent::Pattern::Circle, 0.0f },
        StageEvent{ spiralFirstStartTime, { centerX - 270.0f, spiralY }, StageEvent::Pattern::Spiral, 7.0f },
        StageEvent{ spiralFirstStartTime, { centerX + 270.0f, spiralY }, StageEvent::Pattern::Spiral, -7.0f },
        StageEvent{ spiralSecondStartTime, { centerX - 270.0f, spiralY }, StageEvent::Pattern::Spiral, 7.0f },
        StageEvent{ spiralSecondStartTime, { centerX + 270.0f, spiralY }, StageEvent::Pattern::Spiral, -7.0f },
        StageEvent{ spiralSecondStartTime, { centerX - 125.0f, spiralUpperY }, StageEvent::Pattern::Spiral, 7.0f },
        StageEvent{ spiralSecondStartTime, { centerX + 125.0f, spiralUpperY }, StageEvent::Pattern::Spiral, -7.0f }
    };

    while (nextStageEventIndex < events.size()
           && stageTime >= events[nextStageEventIndex].time)
    {
        const StageEvent& event = events[nextStageEventIndex];
        const float lifeDuration = event.pattern == StageEvent::Pattern::Circle
            ? std::max(1.0f, leaveStartTime - event.time)
            : 5.0f;
        const std::size_t yinYangIndex = yinYangEnemies.size();
        yinYangEnemies.emplace_back(2, event.position, 0.0f, lifeDuration, true);

        if (event.pattern == StageEvent::Pattern::Circle)
        {
            BulletEmitterConfig config = fixedConfig(
                BulletType::Rice,
                6,
                100,
                180.0f,
                360.0f / 100.0f,
                840.0f,
                1.05f,
                1.65f);
            config.bulletSpeedStep = 0.0f;
            config.bulletDeceleration = 600.0f;
            config.bulletSpeedFloor = 105.0f;
            config.maxFireCount = 4;
            config.alignBulletToVelocity = true;
            config.randomizeDirection = true;
            config.randomDirectionSpreadDegrees = 360.0f;

            addStageEmitter(
                StageEnemyKind::YinYang,
                yinYangIndex,
                config,
                3.20f);
        }
        else
        {
            const float spiralFireInterval = event.time >= spiralSecondStartTime
                ? 0.036f
                : 0.020f;
            BulletEmitterConfig config = fixedConfig(
                BulletType::Rice,
                6,
                5,
                180.0f,
                72.0f,
                300.0f,
                spiralFireInterval,
                1.55f);
            config.alignBulletToVelocity = true;
            config.directionStepPerFireDegrees = event.spinSpeed;

            addStageEmitter(
                StageEnemyKind::YinYang,
                yinYangIndex,
                config,
                5.0f);
        }

        ++nextStageEventIndex;
    }
#elif 0
    struct StageEvent
    {
        float time;
        sf::Vector2f position;
        std::size_t colorIndex;
    };

    const float leftX = Constants::PlayAreaLeft + 95.0f;
    const float rightX = Constants::PlayAreaLeft + Constants::PlayAreaWidth - 95.0f;
    const std::array<float, 3> laneY = {
        Constants::PlayAreaTop + 170.0f,
        Constants::PlayAreaTop + 275.0f,
        Constants::PlayAreaTop + 380.0f
    };
    const std::array<std::array<std::size_t, 2>, 3> lanePairs = {
        std::array<std::size_t, 2>{ 0, 1 },
        std::array<std::size_t, 2>{ 1, 2 },
        std::array<std::size_t, 2>{ 0, 2 }
    };

    std::vector<StageEvent> events;
    events.reserve(48);

    constexpr float StartTime = 0.80f;
    constexpr float SpawnSpacing = 0.65f;
    constexpr float SideGap = 0.65f;
    constexpr float CycleGap = 0.85f;
    float time = StartTime;

    for (int cycle = 0; cycle < 4; ++cycle)
    {
        for (int i = 0; i < 3; ++i)
        {
            const auto& pair = lanePairs[static_cast<std::size_t>((i + cycle) % lanePairs.size())];
            for (std::size_t j = 0; j < pair.size(); ++j)
            {
                events.push_back({
                    time,
                    { leftX, laneY[pair[j]] },
                    static_cast<std::size_t>((cycle + i + j) % 4)
                });
            }
            time += SpawnSpacing;
        }

        time += SideGap;

        for (int i = 0; i < 3; ++i)
        {
            const auto& pair = lanePairs[static_cast<std::size_t>((i + cycle) % lanePairs.size())];
            for (std::size_t j = 0; j < pair.size(); ++j)
            {
                events.push_back({
                    time,
                    { rightX, laneY[pair[j]] },
                    static_cast<std::size_t>((cycle + i + j + 1) % 4)
                });
            }
            time += SpawnSpacing;
        }

        time += CycleGap;
    }

    while (nextStageEventIndex < events.size()
           && stageTime >= events[nextStageEventIndex].time)
    {
        const StageEvent& event = events[nextStageEventIndex];
        const std::size_t wispIndex = wispEnemies.size();
        wispEnemies.emplace_back(event.colorIndex, event.position, 0.0f, 1.85f);

        // st3：鬼火晃动停留，发两次随机角度的十五发中玉圈后自行消失。
        BulletEmitterConfig config = fixedConfig(
            BulletType::MediumOrb,
            6,
            15,
            180.0f,
            360.0f / 15.0f,
            430.0f,
            0.38f,
            1.15f);
        config.maxFireCount = 2;
        config.alignBulletToVelocity = false;
        config.randomizeDirection = true;
        config.randomDirectionSpreadDegrees = 360.0f;
        config.randomBulletJitterDegrees = 28.0f;

        addStageEmitter(
            StageEnemyKind::Wisp,
            wispIndex,
            config,
            1.10f);

        ++nextStageEventIndex;
    }
#elif 0
    struct StageEvent
    {
        enum class Kind
        {
            Fairy,
            Butterfly
        };

        float time;
        Kind kind;
        sf::Vector2f position;
        bool fromLeft;
        std::size_t colorIndex;
    };

    const float centerX = Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f;
    const float topY = Constants::PlayAreaTop + 135.0f;
    const sf::Vector2f yinYangPosition = { centerX, topY };
    const float fairyLeftX = Constants::PlayAreaLeft + 150.0f;
    const float fairyRightX = Constants::PlayAreaLeft + Constants::PlayAreaWidth - 150.0f;
    const std::array<float, 4> fairyY = {
        topY - 36.0f,
        topY + 12.0f,
        topY + 60.0f,
        topY + 108.0f
    };

    if (stageTime >= 0.80f && stageTime < StageOneFirstEnd - 0.50f)
    {
        const bool hasActiveYinYang = std::any_of(
            yinYangEnemies.begin(),
            yinYangEnemies.end(),
            [](const YinYangEnemy& enemy)
            {
                return enemy.isActive();
            });

        if (!hasActiveYinYang)
        {
            const std::size_t yinYangIndex = yinYangEnemies.size();
            const float lifeDuration = std::max(0.1f, StageOneFirstEnd - stageTime);
            yinYangEnemies.emplace_back(2, yinYangPosition, 0.0f, lifeDuration);
            yinYangEnemies.back().setInvincibleDuration(3.0f);

            BulletEmitterConfig config = fixedConfig(
                BulletType::MediumOrb,
                6,
                20,
                180.0f,
                360.0f / 20.0f,
                390.0f,
                0.24f,
                1.05f);
            config.alignBulletToVelocity = false;
            config.directionStepPerFireDegrees = 4.0f;

            addStageEmitter(
                StageEnemyKind::YinYang,
                yinYangIndex,
                config,
                lifeDuration);
        }
    }

    std::vector<StageEvent> events;
    events.reserve(37);

    constexpr float FairyStartTime = 1.30f;
    constexpr float FairySpacing = 0.40f;
    constexpr int FairyCount = 34;
    for (int i = 0; i < FairyCount; ++i)
    {
        const bool fromLeft = i % 2 == 0;
        events.push_back({
            FairyStartTime + static_cast<float>(i) * FairySpacing,
            StageEvent::Kind::Fairy,
            {
                fromLeft ? fairyRightX : fairyLeftX,
                fairyY[static_cast<std::size_t>(i) % fairyY.size()]
            },
            fromLeft,
            static_cast<std::size_t>(i) % 4
        });
    }

    const std::array<sf::Vector2f, 3> butterflyPositions = {
        sf::Vector2f{ centerX, Constants::PlayAreaTop + 245.0f },
        sf::Vector2f{ centerX - 170.0f, Constants::PlayAreaTop + 230.0f },
        sf::Vector2f{ centerX + 170.0f, Constants::PlayAreaTop + 230.0f }
    };

    for (std::size_t i = 0; i < butterflyPositions.size(); ++i)
    {
        const float butterflyTime = i == 0
            ? StageOneSecondStart + 1.60f
            : StageOneSecondStart + 7.60f;
        events.push_back({
            butterflyTime,
            StageEvent::Kind::Butterfly,
            butterflyPositions[i],
            true,
            i
        });
    }

    std::sort(events.begin(), events.end(),
        [](const StageEvent& lhs, const StageEvent& rhs)
        {
            return lhs.time < rhs.time;
        });

    while (nextStageEventIndex < events.size()
           && stageTime >= events[nextStageEventIndex].time
           && stageTime < StageOneSecondEnd)
    {
        const StageEvent& event = events[nextStageEventIndex];

        if (event.kind == StageEvent::Kind::Fairy)
        {
            const std::size_t fairyIndex = smallFairies.size();
            smallFairies.emplace_back(
                event.colorIndex,
                event.position,
                0.10f,
                event.fromLeft);

            BulletEmitterConfig config = aimedConfig(
                BulletType::SmallOrb,
                6,
                1,
                0.0f,
                430.0f,
                1.05f,
                1.55f);
            config.alignBulletToVelocity = false;

            addStageEmitter(
                StageEnemyKind::SmallFairy,
                fairyIndex,
                config,
                5.4f);
        }
        else
        {
            const std::size_t butterflyIndex = largeFairies.size();
            largeFairies.emplace_back(event.position, 0.0f, 7.00f);

            BulletEmitterConfig outerConfig = fixedConfig(
                BulletType::MediumOrb,
                6,
                12,
                0.0f,
                360.0f / 12.0f,
                255.0f,
                0.16f,
                1.05f);
            outerConfig.alignBulletToVelocity = false;
            outerConfig.directionStepPerFireDegrees = 11.0f;

            addStageEmitter(
                StageEnemyKind::LargeFairy,
                butterflyIndex,
                outerConfig,
                7.10f);

            BulletEmitterConfig innerConfig = fixedConfig(
                BulletType::MediumOrb,
                10,
                12,
                360.0f / 24.0f,
                360.0f / 12.0f,
                185.0f,
                0.16f,
                0.92f);
            innerConfig.alignBulletToVelocity = false;
            innerConfig.directionStepPerFireDegrees = -8.0f;

            addStageEmitter(
                StageEnemyKind::LargeFairy,
                butterflyIndex,
                innerConfig,
                7.10f);
        }

        ++nextStageEventIndex;
    }
#else
    constexpr float StartTime = 0.80f;
    constexpr float WaitDuration = 30.0f;
    constexpr float EntryAndWaitDuration = 32.40f;

    if (nextStageEventIndex == 0 && stageTime >= StartTime)
    {
        const float centerX = Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f;
        const sf::Vector2f butterflyPosition = {
            centerX,
            Constants::PlayAreaTop + 430.0f
        };
        const std::size_t butterflyIndex = largeFairies.size();
        largeFairies.emplace_back(butterflyPosition, 0.0f, WaitDuration);
        largeFairies.back().setInvincibleDuration(20.0f);

        // st4：单一发射原点，五条等分旋臂用持续加速的角速度完成波态到粒态过渡。
        BulletEmitterConfig config = fixedConfig(
            BulletType::Rice,
            3,
            5,
            0.0f,
            360.0f / 5.0f,
            265.0f,
            Constants::FixedDeltaTime * 2.0f,
            1.45f);

        addStageEmitter(
            StageEnemyKind::LargeFairy,
            butterflyIndex,
            config,
            EntryAndWaitDuration,
            12.0f,
            42.0f);

        ++nextStageEventIndex;
    }

    if (nextStageEventIndex == 1 && stageTime >= StartTime + EntryAndWaitDuration)
    {
        player.addBomb();
        ++nextStageEventIndex;
    }
#endif
#endif
}

void PlayState::setupBossPhases()
{
    bossPhases = {
        { BossPhaseKind::Normal, "", 13000.0f, 50.0f, BossEnemy::MotionMode::NonSpellWideHorizontal },
        { BossPhaseKind::Spell, "小弹「寸土幻庭」", 15000.0f, 45.0f, BossEnemy::MotionMode::Static },
        { BossPhaseKind::Normal, "", 13000.0f, 50.0f, BossEnemy::MotionMode::TriangleLoop },
        { BossPhaseKind::Spell, "针符「十芒流玉」", 15000.0f, 45.0f, BossEnemy::MotionMode::Static },
        { BossPhaseKind::Normal, "", 13000.0f, 50.0f, BossEnemy::MotionMode::ReflectLaser },
        { BossPhaseKind::Spell, "槌符「大小颠倒之梦」", 15000.0f, 45.0f, BossEnemy::MotionMode::Static },
        { BossPhaseKind::Normal, "", 13000.0f, 50.0f, BossEnemy::MotionMode::NonSpellHorizontal },
        { BossPhaseKind::Spell, "槌符「地底的一寸国」", 15000.0f, 45.0f, BossEnemy::MotionMode::Static },
        { BossPhaseKind::LastSpell, "「最后的一寸法师」", 50000.0f, 120.0f, BossEnemy::MotionMode::Static }
    };
}

void PlayState::startBossPhase(std::size_t phaseIndex, float startDelay)
{
    if (phaseIndex >= bossPhases.size())
    {
        if (!bossBattleFinished)
        {
            SaveData::addClear();
        }
        bossPhaseActive = false;
        bossBattleFinished = true;
        bossEmitters.clear();
        return;
    }

    bossStartConfirmationActive = phaseIndex == 0;
    bossStartConfirmTimer = bossStartConfirmationActive ? 10.0f : 0.0f;
    if (bossStartConfirmationActive)
    {
        GameSettings::BossMusicActive = false;
    }

    currentBossPhaseIndex = phaseIndex;
    bossPhaseTime = 0.0f;
    secondSpellKnifeTimer = 0.0f;
    fourthSpellAttackTimer = 0.0f;
    fourthSpellAttackIndex = 0;
    spellBonusFailed = false;
    timeoutWarningSecond = -1;
    bossPhaseActive = true;

    const BossPhase& phase = bossPhases[currentBossPhaseIndex];
    bossPhaseTimeLimit = phase.timeLimit;
    const bool spellPhase = phase.kind == BossPhaseKind::Spell
        || phase.kind == BossPhaseKind::LastSpell;
    bossPhaseDelayTimer = std::max(0.0f, startDelay)
        + (spellPhase ? SpellEntryCooldown : 0.0f);
    const BossEnemy::HealthRingMode ringMode = phase.kind == BossPhaseKind::Normal
        ? BossEnemy::HealthRingMode::NormalSegment
        : phase.kind == BossPhaseKind::Spell
            ? BossEnemy::HealthRingMode::SpellSegment
            : BossEnemy::HealthRingMode::FullRing;

    if (spellPhase)
    {
        SoundManager::play(SoundEffect::SpellStart);
        clearEnemyBulletsIntoPoints();
        if (const std::optional<std::size_t> spellIndex = bossSpellIndex(currentBossPhaseIndex))
        {
            SaveData::recordSpellAttempt(*spellIndex);
        }
        spellBonusValue = std::min<std::uint32_t>(
            9999999u,
            1000000u + pointCount * 20u);
    }
    else
    {
        spellBonusValue = 0;
    }

    bossEnemy.setPhasePositionOffset(currentBossPhaseIndex == 1
        ? sf::Vector2f{ 0.0f, 86.0f }
        : currentBossPhaseIndex == 3
            ? sf::Vector2f{ 0.0f, 58.0f }
            : currentBossPhaseIndex == 4
                ? sf::Vector2f{ 0.0f, 12.0f }
            : sf::Vector2f{ 0.0f, 0.0f });
    bossEnemy.beginPhase(
        phase.health,
        (spellPhase ? 1.2f : 0.0f) + bossPhaseDelayTimer,
        phase.motionMode,
        ringMode);
    bossEmitters.clear();
    freeStageEmitters.clear();
    fourthNonLaserBursts.clear();
    fourthSpellBoundaryBursts.clear();
    fourthSpellFixedBullets.clear();
    fourthSpellMovingOrbs.clear();
    fourthSpellBloomSources.clear();

    if (phase.kind == BossPhaseKind::Normal)
    {
        if (currentBossPhaseIndex == 0)
        {
            BulletEmitterConfig fountain = fixedConfig(
                BulletType::Dot,
                6,
                5,
                0.0f,
                16.0f,
                330.0f,
                0.045f,
                1.65f);
            fountain.randomizeDirection = true;
            fountain.randomDirectionSpreadDegrees = 82.0f;
            fountain.randomBulletJitterDegrees = 22.0f;
            fountain.bulletAcceleration = { 0.0f, 360.0f };
            fountain.alignBulletToVelocity = false;
            addBossEmitter(fountain, phase.timeLimit);

            BulletEmitterConfig cornerSplash = fixedConfig(
                BulletType::Dot,
                6,
                2,
                0.0f,
                86.0f,
                430.0f,
                0.12f,
                1.55f);
            cornerSplash.randomizeDirection = true;
            cornerSplash.randomDirectionSpreadDegrees = 34.0f;
            cornerSplash.randomBulletJitterDegrees = 12.0f;
            cornerSplash.bulletAcceleration = { 0.0f, 360.0f };
            cornerSplash.alignBulletToVelocity = false;
            addBossEmitter(cornerSplash, phase.timeLimit);
        }
        else if (currentBossPhaseIndex == 2)
        {
            BulletEmitterConfig knifeEllipse = fixedConfig(
                BulletType::Knife,
                3,
                35,
                0.0f,
                360.0f / 35.0f,
                330.0f,
                0.32f,
                1.08f);
            knifeEllipse.bulletVelocityScale = { 1.38f, 0.62f };
            knifeEllipse.rotateVelocityScaleWithDirection = true;
            knifeEllipse.alignBulletToVelocity = true;
            addBossEmitter(knifeEllipse, phase.timeLimit, 25.0f);
        }
        else if (currentBossPhaseIndex == 4)
        {
            // Normal 3 fires once whenever the boss starts a random reposition.
        }
        else if (currentBossPhaseIndex == 6)
        {
            // Normal 4 uses top-board laser volleys and delayed orb conversion.
        }
        else
        {
            BulletEmitterConfig aimed = aimedConfig(
                BulletType::SmallOrb,
                3,
                5,
                11.0f,
                230.0f,
                0.58f,
                1.55f);
            aimed.directionStepPerFireDegrees = 5.0f;
            addBossEmitter(aimed, phase.timeLimit);

            BulletEmitterConfig ring = fixedConfig(
                BulletType::MediumOrb,
                5,
                16,
                90.0f,
                360.0f / 16.0f,
                145.0f,
                1.35f,
                1.25f);
            addBossEmitter(ring, phase.timeLimit, 18.0f);
        }
    }
    else if (phase.kind == BossPhaseKind::LastSpell)
    {
        lastSpellPatternStage = 0;
        configureLastSpellPattern(lastSpellPatternStage);
    }
    else if (currentBossPhaseIndex == 1)
    {
        BulletEmitterConfig firstStream = fixedConfig(
            BulletType::Dot,
            0,
            3,
            14.0f,
            6.2f,
            315.0f,
            0.023f,
            1.48f);
        firstStream.randomizeColor = true;
        firstStream.randomColorCount = 8;
        firstStream.randomBulletJitterDegrees = 23.0f;
        firstStream.alignBulletToVelocity = false;
        addBossEmitter(firstStream, phase.timeLimit, 0.0f, 0.0f, 0.38f, 0.022f, 56.0f, 270.0f, 160.0f, true);

        BulletEmitterConfig secondStream = fixedConfig(
            BulletType::Dot,
            0,
            3,
            194.0f,
            6.2f,
            315.0f,
            0.023f,
            1.48f);
        secondStream.randomizeColor = true;
        secondStream.randomColorCount = 8;
        secondStream.randomBulletJitterDegrees = 23.0f;
        secondStream.alignBulletToVelocity = false;
        addBossEmitter(secondStream, phase.timeLimit, 0.0f, 0.0f, 0.38f, 0.022f, 56.0f, 90.0f, 160.0f, true);
    }
    else if (currentBossPhaseIndex == 3)
    {
        // Spell 2 uses timed knife bursts from updateBossBattle().
    }
    else if (currentBossPhaseIndex == 5)
    {
        // Spell 3 alternates giant ring bullets and tiny particle waves in updateBossBattle().
    }
    else if (currentBossPhaseIndex == 7)
    {
        spawnFourthSpellFixedField();
    }
    else
    {
        const bool orbitSpell = phase.motionMode == BossEnemy::MotionMode::Orbit;
        BulletEmitterConfig spiral = fixedConfig(
            BulletType::Rice,
            3,
            orbitSpell ? 6 : 8,
            90.0f,
            360.0f / static_cast<float>(orbitSpell ? 6 : 8),
            orbitSpell ? 235.0f : 210.0f,
            orbitSpell ? 0.11f : 0.14f,
            1.35f);
        addBossEmitter(spiral, phase.timeLimit, orbitSpell ? 46.0f : 34.0f);

        BulletEmitterConfig ring = fixedConfig(
            BulletType::MediumOrb,
            4,
            18,
            90.0f,
            360.0f / 18.0f,
            160.0f,
            0.92f,
            1.15f);
        addBossEmitter(ring, phase.timeLimit, orbitSpell ? -12.0f : 16.0f);
    }
}

void PlayState::updateBossBattle(float dt)
{
    if (!bossPhaseActive || bossBattleFinished || !bossEnemy.isPresent())
    {
        return;
    }

    spellResultTimer = std::max(0.0f, spellResultTimer - dt);
    if (bossStartConfirmationActive)
    {
        bossStartConfirmTimer = std::max(0.0f, bossStartConfirmTimer - dt);
        if (InputManager::isKeyDown(sf::Keyboard::Key::Z) || bossStartConfirmTimer <= 0.0f)
        {
            confirmBossBattleStart();
        }
        return;
    }

    if (bossPhaseDelayTimer > 0.0f)
    {
        bossPhaseDelayTimer = std::max(0.0f, bossPhaseDelayTimer - dt);
        bombWasActiveLastFrame = playerBomb.isActive();
        return;
    }

    bossPhaseTime += dt;

    const BossPhase& phase = bossPhases[currentBossPhaseIndex];
    const bool spellPhase = phase.kind == BossPhaseKind::Spell
        || phase.kind == BossPhaseKind::LastSpell;
    const float remaining = bossPhaseTimeLimit - bossPhaseTime;

    if (remaining > 0.0f && remaining <= 10.0f)
    {
        const int warningSecond = static_cast<int>(std::ceil(remaining));
        if (warningSecond != timeoutWarningSecond)
        {
            timeoutWarningSecond = warningSecond;
            SoundManager::play(SoundEffect::TimeoutWarning);
        }
    }

    if (spellPhase && spellBonusValue > 0)
    {
        spellBonusValue = spellBonusValue > 100u ? spellBonusValue - 100u : 0u;
    }

    if (phase.kind == BossPhaseKind::LastSpell)
    {
        const float ratio = bossEnemy.healthRatio();
        std::size_t targetStage = ratio > 0.80f ? 0
                                : ratio > 0.55f ? 1
                                : ratio > 0.30f ? 2
                                : ratio > 0.05f ? 3
                                                 : 4;
        if (bossPhaseTimeLimit - bossPhaseTime <= 50.0f && targetStage < 4)
        {
            targetStage = 4;
        }

        if (targetStage != lastSpellPatternStage)
        {
            for (std::size_t stage = lastSpellPatternStage + 1; stage <= targetStage; ++stage)
            {
                configureLastSpellPattern(stage);
            }
            lastSpellPatternStage = targetStage;
        }
    }
    else if (currentBossPhaseIndex == 3)
    {
        secondSpellKnifeTimer -= dt;
        if (secondSpellKnifeTimer <= 0.0f)
        {
            secondSpellKnifeTimer += 2.55f;
            spawnSecondSpellKnifeBurst();
        }
    }
    else if (currentBossPhaseIndex == 4)
    {
        secondSpellKnifeTimer -= dt;
        if (secondSpellKnifeTimer <= 0.0f)
        {
            secondSpellKnifeTimer += 2.0f;
            BulletEmitterConfig reflectedLaser = fixedConfig(
                BulletType::Laser,
                6,
                16,
                0.0f,
                7.6f,
                295.0f,
                99.0f,
                0.88f);
            reflectedLaser.maxFireCount = 1;
            reflectedLaser.bulletBounceCount = 2;
            reflectedLaser.alternateColor = true;
            reflectedLaser.alternateColorIndex = 3;
            reflectedLaser.randomBulletJitterDegrees = 1.2f;
            reflectedLaser.alignBulletToVelocity = true;
            addFreeStageEmitter(bossEnemy.position(), { 0.0f, 0.0f }, reflectedLaser, 0.05f);
            bossEnemy.triggerReflectLaserMove();
            bossEnemy.consumeMoveTriggered();
        }
    }
    else if (currentBossPhaseIndex == 5)
    {
        secondSpellKnifeTimer -= dt;
        if (secondSpellKnifeTimer <= 0.0f)
        {
            secondSpellKnifeTimer += 0.40f;
            spawnThirdSpellInversionBurst();
        }
    }
    else if (currentBossPhaseIndex == 6)
    {
        secondSpellKnifeTimer -= dt;
        if (secondSpellKnifeTimer <= 0.0f)
        {
            secondSpellKnifeTimer += 4.05f;
            spawnFourthNonLaserVolley();
        }
        updateFourthNonLaserBursts();
    }
    else if (currentBossPhaseIndex == 7)
    {
        updateFourthSpellPattern(dt);
    }

    if (spellPhase && playerBomb.isActive() && !bombWasActiveLastFrame)
    {
        failSpellBonus();
    }
    bombWasActiveLastFrame = playerBomb.isActive();

    if (bossPhaseTime >= bossPhaseTimeLimit)
    {
        if (spellPhase)
        {
            failSpellBonus();
        }
        finishBossPhase(false);
    }
}

void PlayState::finishBossPhase(bool defeatedByPlayer)
{
    if (!bossPhaseActive || currentBossPhaseIndex >= bossPhases.size())
    {
        return;
    }

    const BossPhase& phase = bossPhases[currentBossPhaseIndex];
    const bool spellPhase = phase.kind == BossPhaseKind::Spell
        || phase.kind == BossPhaseKind::LastSpell;

    for (auto& bossEmitter : bossEmitters)
    {
        greenPointManager.spawn(bossEmitter.emitter.destroyBulletsInPlayArea());
    }
    bossEmitters.clear();
    for (auto& freeEmitter : freeStageEmitters)
    {
        greenPointManager.spawn(freeEmitter.emitter.destroyBulletsInPlayArea());
    }
    freeStageEmitters.clear();
    fourthNonLaserBursts.clear();
    clearFourthSpellSpecialBulletsIntoPoints();

    if (spellPhase)
    {
        if (phase.kind == BossPhaseKind::Spell && defeatedByPlayer)
        {
            bluePointManager.spawnBurst(bossEnemy.position(), 30);
        }

        if (defeatedByPlayer && !spellBonusFailed)
        {
            if (const std::optional<std::size_t> spellIndex = bossSpellIndex(currentBossPhaseIndex))
            {
                SaveData::recordSpellCapture(*spellIndex);
            }
            spellResultText = "Get Spell Card Bonus!!";
            spellResultScore = spellBonusValue;
            score = std::min<std::uint32_t>(999999999u, score + spellBonusValue);
            updateHighScore();
            SoundManager::play(SoundEffect::CardGet);
        }
        else
        {
            spellResultText = "Bonus Failed...";
            spellResultScore = 0;
        }
        spellResultTimer = 2.2f;
    }

    const std::size_t nextPhaseIndex = currentBossPhaseIndex + 1;
    if (nextPhaseIndex >= bossPhases.size() && defeatedByPlayer)
    {
        startGameClearSequence();
        return;
    }

    startBossPhase(nextPhaseIndex, nextPhaseIndex < bossPhases.size() ? 1.0f : 0.0f);
}

void PlayState::confirmBossBattleStart()
{
    bossStartConfirmationActive = false;
    bossStartConfirmTimer = 0.0f;
    bossPhaseTime = 0.0f;
    timeoutWarningSecond = -1;
    GameSettings::BossMusicActive = true;
}

void PlayState::startGameClearSequence()
{
    clearBonusValue = std::min<std::uint32_t>(
        999999999u,
        1000000u
            + static_cast<std::uint32_t>(std::max(0, player.lifeCount())) * 90000u
            + static_cast<std::uint32_t>(std::max(0, player.bombCount())) * 20000u);
    score = std::min<std::uint32_t>(999999999u, score + clearBonusValue);
    updateHighScore();
    SaveData::addClear();
    bossPhaseActive = false;
    bossBattleFinished = true;
    gameClearActive = true;
    gameClearTimer = spellResultTimer > 0.0f ? -1.0f : 4.0f;
    playerWeapon.setForceOptionsHidden(true);
}

void PlayState::forceGameClear()
{
    if (gameClearActive)
    {
        return;
    }

    spellResultTimer = 0.0f;
    clearEnemyBulletsIntoPoints();
    clearStageActorsAndBullets();
    bossEmitters.clear();
    freeStageEmitters.clear();
    bossPhaseActive = false;
    bossStartConfirmationActive = false;
    GameSettings::BossMusicActive = false;
    startGameClearSequence();
}

void PlayState::clearStageActorsAndBullets()
{
    largeFairyEmitter.clearBullets();
    for (auto& stageEmitter : stageEmitters)
    {
        stageEmitter.emitter.clearBullets();
    }
    for (auto& freeEmitter : freeStageEmitters)
    {
        freeEmitter.emitter.clearBullets();
    }
    for (auto& bossEmitter : bossEmitters)
    {
        bossEmitter.emitter.clearBullets();
    }

    largeFairies.clear();
    smallFairies.clear();
    wispEnemies.clear();
    yinYangEnemies.clear();
    stageEmitters.clear();
    freeStageEmitters.clear();
    bossEmitters.clear();
    fourthNonLaserBursts.clear();
    fourthSpellBoundaryBursts.clear();
    fourthSpellFixedBullets.clear();
    fourthSpellMovingOrbs.clear();
    fourthSpellBloomSources.clear();
}

void PlayState::failSpellBonus()
{
    if (!bossPhaseActive || currentBossPhaseIndex >= bossPhases.size())
    {
        return;
    }

    const BossPhaseKind kind = bossPhases[currentBossPhaseIndex].kind;
    if (kind == BossPhaseKind::Spell || kind == BossPhaseKind::LastSpell)
    {
        spellBonusFailed = true;
        spellBonusValue = 0;
    }
}

void PlayState::configureLastSpellPattern(std::size_t patternStage)
{
    const float remainingDuration = std::max(0.1f, bossPhaseTimeLimit - bossPhaseTime);
    const std::size_t clampedStage = std::min<std::size_t>(patternStage, 4);
    const float stage = static_cast<float>(clampedStage);

    if (clampedStage == 0)
    {
        constexpr std::size_t CenterCount = 13;
        BulletEmitterConfig centerRing = fixedConfig(
            BulletType::LightOrb,
            6,
            CenterCount,
            180.0f,
            360.0f / static_cast<float>(CenterCount),
            150.0f,
            0.58f,
            1.1f);
        centerRing.randomizeDirection = true;
        centerRing.randomDirectionSpreadDegrees = 360.0f;
        centerRing.randomBulletJitterDegrees = 3.0f;
        centerRing.alignBulletToVelocity = false;
        addBossEmitter(centerRing, remainingDuration);
    }
    else if (clampedStage == 1)
    {
        constexpr std::size_t SideCount = 11;
        for (const float side : { -1.0f, 1.0f })
        {
            BulletEmitterConfig greenRing = fixedConfig(
                BulletType::LightOrb,
                5,
                SideCount,
                side < 0.0f ? 150.0f : 210.0f,
                360.0f / static_cast<float>(SideCount),
                210.0f + stage * 11.0f,
                std::max(0.42f, 0.70f - stage * 0.055f),
                1.05f);
            greenRing.sourceOffset = { side * 126.0f, 18.0f };
            greenRing.randomizeDirection = true;
            greenRing.randomDirectionSpreadDegrees = 360.0f;
            greenRing.randomBulletJitterDegrees = 5.0f + stage * 1.1f;
            greenRing.alignBulletToVelocity = false;
            addBossEmitter(greenRing, remainingDuration);
        }
    }
    else if (clampedStage == 2)
    {
        for (const float side : { -1.0f, 1.0f })
        {
            BulletEmitterConfig blueAimed = aimedConfig(
                BulletType::LightOrb,
                3,
                4 + clampedStage,
                0.0f,
                240.0f + stage * 12.0f,
                std::max(0.68f, 1.12f - stage * 0.07f),
                1.0f);
            blueAimed.sourceOffset = { side * 176.0f, 34.0f };
            blueAimed.bulletSourceStep = { 0.0f, 13.0f };
            blueAimed.randomBulletJitterDegrees = 0.7f;
            blueAimed.alignBulletToVelocity = false;
            addBossEmitter(blueAimed, remainingDuration);
        }
    }
    else if (clampedStage == 3)
    {
        BulletEmitterConfig purpleSeal = fixedConfig(
            BulletType::LightOrb,
            2,
            16,
            180.0f,
            360.0f / 16.0f,
            380.0f,
            0.30f,
            1.12f);
        purpleSeal.directionStepPerFireDegrees = 2.4f;
        purpleSeal.oscillateDirectionStep = true;
        purpleSeal.randomBulletJitterDegrees = 0.55f;
        purpleSeal.alignBulletToVelocity = false;
        addBossEmitter(purpleSeal, remainingDuration);
    }
    else if (clampedStage == 4)
    {
        BulletEmitterConfig redEven = aimedConfig(
            BulletType::LightOrb,
            1,
            6,
            7.2f,
            560.0f,
            0.46f,
            1.0f);
        redEven.randomBulletJitterDegrees = 0.8f;
        redEven.alignBulletToVelocity = false;
        addBossEmitter(redEven, remainingDuration);
    }
}

void PlayState::spawnSecondSpellKnifeBurst()
{
    constexpr std::size_t DirectionCount = 10;
    constexpr float KnifeSpeed = 420.0f;
    constexpr float TrailDuration = 1.55f;
    const sf::Vector2f source = bossEnemy.position();
    const sf::Vector2f playerDirection = player.hitboxCenter() - source;
    const float aimedDirection = std::atan2(playerDirection.x, -playerDirection.y)
        * 180.0f / 3.14159265358979323846f;

    for (std::size_t i = 0; i < DirectionCount; ++i)
    {
        // 奇数自机基准：其中一条刀弹直接指向自机，其余方向等角展开。
        const float direction = aimedDirection
            + static_cast<float>(i) * 360.0f / static_cast<float>(DirectionCount);

        BulletEmitterConfig knife = fixedConfig(
            BulletType::Knife,
            3,
            1,
            direction,
            0.0f,
            KnifeSpeed,
            99.0f,
            1.12f);
        knife.maxFireCount = 1;
        knife.alignBulletToVelocity = true;
        addFreeStageEmitter(source, { 0.0f, 0.0f }, knife, 0.02f);

        const float radians = direction * 3.14159265358979323846f / 180.0f;
        const sf::Vector2f velocity = {
            std::sin(radians) * KnifeSpeed,
            -std::cos(radians) * KnifeSpeed
        };
        const sf::Vector2f backwardOffset = {
            -std::sin(radians) * 42.0f,
            std::cos(radians) * 42.0f
        };

        BulletEmitterConfig yellowOrb = fixedConfig(
            BulletType::SmallOrb,
            13,
            2,
            0.0f,
            0.0f,
            112.0f,
            0.075f,
            1.12f);
        yellowOrb.randomizeDirection = true;
        yellowOrb.randomDirectionSpreadDegrees = 360.0f;
        yellowOrb.randomBulletJitterDegrees = 10.0f;
        yellowOrb.sourceOffset = backwardOffset;
        yellowOrb.alignBulletToVelocity = false;
        addFreeStageEmitter(source, velocity, yellowOrb, TrailDuration);
    }
}

void PlayState::spawnThirdSpellInversionBurst()
{
    const sf::Vector2f source = bossEnemy.position();
    const float phase = bossPhaseTime * 1.35f;
    const float pulse = (std::sin(phase) + 1.0f) * 0.5f;
    const int waveIndex = static_cast<int>(bossPhaseTime / 0.40f);
    const bool largeWave = waveIndex % 2 == 0;
    constexpr std::array<std::size_t, 6> VividLightOrbColors = { 1, 2, 3, 4, 5, 6 };
    const std::size_t baseColor = VividLightOrbColors[
        static_cast<std::size_t>(waveIndex) % VividLightOrbColors.size()];
    const std::size_t secondaryColor = VividLightOrbColors[
        (static_cast<std::size_t>(waveIndex) + 2) % VividLightOrbColors.size()];
    const std::size_t tertiaryColor = VividLightOrbColors[
        (static_cast<std::size_t>(waveIndex) + 4) % VividLightOrbColors.size()];
    const float spin = bossPhaseTime * 54.0f;

    if (largeWave)
    {
        BulletEmitterConfig giantRing = fixedConfig(
            BulletType::LightOrb,
            baseColor,
            15,
            spin,
            360.0f / 15.0f,
            82.0f + pulse * 46.0f,
            99.0f,
            1.35f + pulse * 0.82f);
        giantRing.maxFireCount = 1;
        giantRing.directionStepPerFireDegrees = 0.0f;
        giantRing.alignBulletToVelocity = false;
        giantRing.randomBulletJitterDegrees = 2.0f;
        addFreeStageEmitter(source, { 0.0f, 0.0f }, giantRing, 0.05f);

        BulletEmitterConfig innerDust = fixedConfig(
            BulletType::LightOrb,
            secondaryColor,
            36,
            spin + 360.0f / 36.0f * 0.5f,
            360.0f / 36.0f,
            285.0f - pulse * 62.0f,
            99.0f,
            0.34f + (1.0f - pulse) * 0.12f);
        innerDust.maxFireCount = 1;
        innerDust.randomBulletJitterDegrees = 6.0f;
        innerDust.alignBulletToVelocity = false;
        addFreeStageEmitter(source, { 0.0f, 0.0f }, innerDust, 0.05f);
    }
    else
    {
        BulletEmitterConfig particleCloud = fixedConfig(
            BulletType::LightOrb,
            tertiaryColor,
            54,
            -spin * 0.85f,
            360.0f / 54.0f,
            305.0f + (1.0f - pulse) * 76.0f,
            99.0f,
            0.32f + pulse * 0.13f);
        particleCloud.maxFireCount = 1;
        particleCloud.randomBulletJitterDegrees = 5.5f + pulse * 5.0f;
        particleCloud.alignBulletToVelocity = false;
        addFreeStageEmitter(source, { 0.0f, 0.0f }, particleCloud, 0.05f);

        BulletEmitterConfig delayedRing = fixedConfig(
            BulletType::LightOrb,
            secondaryColor,
            12,
            -spin * 0.55f + 18.0f,
            360.0f / 12.0f,
            92.0f + (1.0f - pulse) * 38.0f,
            99.0f,
            1.22f + (1.0f - pulse) * 0.70f);
        delayedRing.maxFireCount = 1;
        delayedRing.alignBulletToVelocity = false;
        delayedRing.randomBulletJitterDegrees = 1.5f;
        addFreeStageEmitter(source, { 0.0f, 0.0f }, delayedRing, 0.05f);
    }
}

void PlayState::spawnFourthNonLaserVolley()
{
    constexpr std::size_t LaserCount = 20;
    constexpr float LaserSpeed = 250.0f;
    constexpr float LaserVisualScale = 0.72f;
    constexpr float LaserHitHalfLength = 256.0f * LaserVisualScale * 0.42f;
    const float top = Constants::PlayAreaTop - 18.0f;
    const float left = Constants::PlayAreaLeft + 72.0f;
    const float right = Constants::PlayAreaLeft + Constants::PlayAreaWidth - 72.0f;
    const float bottom = Constants::PlayAreaTop + Constants::PlayAreaHeight;

    for (std::size_t i = 0; i < LaserCount; ++i)
    {
        const sf::Vector2f source = {
            randomFloat(left, right),
            top
        };
        const float direction = randomFloat(172.0f, 188.0f);
        const float radians = direction * 3.14159265358979323846f / 180.0f;
        const sf::Vector2f unit = {
            std::sin(radians),
            -std::cos(radians)
        };
        const float centerTravel = (bottom - source.y) / std::max(0.01f, unit.y);
        const float conversionTravel = std::max(0.0f, centerTravel - LaserHitHalfLength);
        const sf::Vector2f impact = source + unit * centerTravel;
        const sf::Vector2f stoppedCenter = source + unit * conversionTravel;
        const std::size_t laserColorIndex = i % 2 == 0 ? 6 : 3;

        BulletEmitterConfig laser = fixedConfig(
            BulletType::Laser,
            laserColorIndex,
            1,
            direction,
            0.0f,
            LaserSpeed,
            99.0f,
            LaserVisualScale);
        laser.maxFireCount = 1;
        laser.alignBulletToVelocity = true;
        const float travelTime = conversionTravel / LaserSpeed;
        addFreeStageEmitter(source, { 0.0f, 0.0f }, laser, travelTime, 0.0f, true);

        fourthNonLaserBursts.push_back({
            bossPhaseTime + travelTime,
            impact - unit * 112.0f,
            impact - unit * 12.0f,
            stoppedCenter,
            direction,
            laserColorIndex,
            false
        });
    }
}

void PlayState::updateFourthNonLaserBursts()
{
    std::vector<FourthNonLaserBurst> pending;
    pending.reserve(fourthNonLaserBursts.size());

    for (const FourthNonLaserBurst& burst : fourthNonLaserBursts)
    {
        if (bossPhaseTime < burst.triggerTime)
        {
            pending.push_back(burst);
            continue;
        }

        if (!burst.waitingForOrbConversion)
        {
            constexpr float StopDelay = 0.5f;
            BulletEmitterConfig stoppedLaser = fixedConfig(
                BulletType::Laser,
                burst.colorIndex,
                1,
                burst.directionDegrees,
                0.0f,
                0.01f,
                99.0f,
                0.72f);
            stoppedLaser.maxFireCount = 1;
            stoppedLaser.alignBulletToVelocity = true;
            addFreeStageEmitter(burst.stoppedCenter, { 0.0f, 0.0f }, stoppedLaser, StopDelay, 0.0f, true);

            FourthNonLaserBurst delayedBurst = burst;
            delayedBurst.triggerTime = burst.triggerTime + StopDelay;
            delayedBurst.waitingForOrbConversion = true;
            pending.push_back(delayedBurst);
            continue;
        }

        const sf::Vector2f line = burst.end - burst.start;
        for (std::size_t i = 0; i < 6; ++i)
        {
            const float t = randomFloat(0.08f, 0.98f);
            const sf::Vector2f position = burst.start + line * t;
            const float direction = randomFloat(-78.0f, 78.0f);

            BulletEmitterConfig orb = fixedConfig(
                BulletType::SmallOrb,
                (i + static_cast<std::size_t>(bossPhaseTime * 10.0f)) % Bullet::availableColorCount(BulletType::SmallOrb),
                1,
                direction,
                0.0f,
                randomFloat(92.0f, 165.0f),
                99.0f,
                1.05f);
            orb.maxFireCount = 1;
            orb.alignBulletToVelocity = false;
            addFreeStageEmitter(position, { 0.0f, 0.0f }, orb, 0.05f);
        }
    }

    fourthNonLaserBursts = std::move(pending);
}

void PlayState::spawnFourthSpellFixedField()
{
    constexpr std::size_t YellowMediumOrb = 6;
    const float left = Constants::PlayAreaLeft - 36.0f;
    const float right = Constants::PlayAreaLeft + Constants::PlayAreaWidth + 36.0f;
    const float top = Constants::PlayAreaTop - 10.0f;
    const float bottom = Constants::PlayAreaTop + Constants::PlayAreaHeight + 36.0f;
    constexpr float Step = 64.0f;
    constexpr float RowRevealInterval = 0.085f;
    constexpr float RowOffsetAmplitude = 22.0f;

    fourthSpellFixedBullets.clear();
    std::size_t rowIndex = 0;
    for (float y = top; y <= bottom; y += Step)
    {
        const float rowOffset = std::sin(static_cast<float>(rowIndex) * 1.73f) * RowOffsetAmplitude;
        for (float x = left + rowOffset; x <= right; x += Step)
        {
            fourthSpellFixedBullets.push_back({
                Bullet(
                    BulletType::MediumOrb,
                    YellowMediumOrb,
                    sf::Vector2f{ x, y },
                    sf::Vector2f{ 0.0f, 0.0f },
                    2.0f,
                    false),
                static_cast<float>(rowIndex) * RowRevealInterval,
                false
            });
        }
        ++rowIndex;
    }
}

void PlayState::updateFourthSpellPattern(float dt)
{
    const bool fixedFieldReady = std::all_of(
        fourthSpellFixedBullets.begin(),
        fourthSpellFixedBullets.end(),
        [](const FourthSpellFixedBullet& fixedBullet)
        {
            return fixedBullet.visible;
        });
    if (!fixedFieldReady)
    {
        fourthSpellAttackTimer = 0.0f;
        return;
    }

    fourthSpellAttackTimer -= dt;
    if (fourthSpellAttackTimer <= 0.0f)
    {
        if (fourthSpellAttackIndex % 2 == 0)
        {
            spawnFourthSpellTwinRings();
            fourthSpellAttackTimer += 4.15f;
        }
        else
        {
            spawnFourthSpellBoundFan();
            fourthSpellAttackTimer += 6.35f;
        }
        ++fourthSpellAttackIndex;
    }

    updateFourthSpellBoundaryBursts();
}

void PlayState::spawnFourthSpellTwinRings()
{
    constexpr std::size_t YellowLightOrb = 6;
    constexpr std::size_t RingCount = 32;
    const float baseAngle = 180.0f + randomFloat(-24.0f, 24.0f);
    const sf::Vector2f source = bossEnemy.position();

    for (int ring = 0; ring < 2; ++ring)
    {
        for (std::size_t i = 0; i < RingCount; ++i)
        {
            const float direction = baseAngle
                + static_cast<float>(i) * 360.0f / static_cast<float>(RingCount);
            const sf::Vector2f velocity = directionVector(direction, 188.0f);
            fourthSpellMovingOrbs.push_back({
                Bullet(
                    BulletType::LightOrb,
                    YellowLightOrb,
                    source,
                    velocity,
                    2.3f,
                    false),
                velocity,
                0.0f,
                ring,
                direction,
                0.0f,
                188.0f
            });
        }
    }
}

void PlayState::spawnFourthSpellBoundFan()
{
    constexpr std::size_t YellowLightOrb = 6;
    constexpr float BundleSpeed = 235.0f;
    constexpr float BoundaryInset = 64.0f;
    const sf::Vector2f source = bossEnemy.position();
    const float aimedDirection = directionFromVector(player.hitboxCenter() - source);

    const float left = Constants::PlayAreaLeft;
    const float right = Constants::PlayAreaLeft + Constants::PlayAreaWidth;
    const float top = Constants::PlayAreaTop;
    const float bottom = Constants::PlayAreaTop + Constants::PlayAreaHeight;

    for (std::size_t i = 0; i < 6; ++i)
    {
        const float direction = aimedDirection + static_cast<float>(i) * 360.0f / 6.0f;
        const sf::Vector2f unit = directionVector(direction);
        float bestDistance = 100000.0f;
        if (unit.x > 0.001f)
        {
            const float distance = (right - BoundaryInset - source.x) / unit.x;
            if (distance > 0.0f && distance < bestDistance)
            {
                bestDistance = distance;
            }
        }
        else if (unit.x < -0.001f)
        {
            const float distance = (left + BoundaryInset - source.x) / unit.x;
            if (distance > 0.0f && distance < bestDistance)
            {
                bestDistance = distance;
            }
        }
        if (unit.y > 0.001f)
        {
            const float distance = (bottom - BoundaryInset - source.y) / unit.y;
            if (distance > 0.0f && distance < bestDistance)
            {
                bestDistance = distance;
            }
        }
        else if (unit.y < -0.001f)
        {
            const float distance = (top + BoundaryInset - source.y) / unit.y;
            if (distance > 0.0f && distance < bestDistance)
            {
                bestDistance = distance;
            }
        }

        if (bestDistance < 99999.0f)
        {
            fourthSpellBloomSources.push_back({
                Bullet(
                    BulletType::LightOrb,
                    YellowLightOrb,
                    source,
                    unit * BundleSpeed,
                    2.3f,
                    false),
                unit * BundleSpeed,
                bossPhaseTime + bestDistance / BundleSpeed,
                false
            });
        }
    }
}

void PlayState::updateFourthSpellBoundaryBursts()
{
    std::vector<FourthSpellBoundaryBurst> pending;
    pending.reserve(fourthSpellBoundaryBursts.size());

    for (const FourthSpellBoundaryBurst& burst : fourthSpellBoundaryBursts)
    {
        if (bossPhaseTime < burst.triggerTime)
        {
            pending.push_back(burst);
            continue;
        }

        BulletEmitterConfig fan = fixedConfig(
            BulletType::LightOrb,
            6,
            12,
            burst.inwardDirection + randomFloat(-12.0f, 12.0f),
            170.0f / 11.0f,
            186.0f,
            99.0f,
            2.3f);
        fan.maxFireCount = 1;
        fan.randomBulletJitterDegrees = 8.0f;
        fan.alignBulletToVelocity = false;
        addFreeStageEmitter(burst.position, { 0.0f, 0.0f }, fan, 0.05f);
    }

    fourthSpellBoundaryBursts = std::move(pending);
}

void PlayState::addBossEmitter(const BulletEmitterConfig& config,
                               float duration,
                               float spinSpeed,
                               float spinAcceleration,
                               float angleStepSpeed,
                               float angleStepAcceleration,
                               float sourceOrbitRadius,
                               float sourceOrbitAngle,
                               float sourceOrbitSpeed,
                               bool fireBackwardAlongSourceTangent)
{
    BossEmitter bossEmitter;
    bossEmitter.emitter.setConfig(config);
    bossEmitter.emitter.bindTo([this]()
    {
        return bossEnemy.position();
    });
    bossEmitter.endTime = bossPhaseTime + duration;
    bossEmitter.spinSpeed = spinSpeed;
    bossEmitter.spinAcceleration = spinAcceleration;
    bossEmitter.spinAngle = config.directionDegrees;
    bossEmitter.angleStepDegrees = config.angleStepDegrees;
    bossEmitter.angleStepSpeed = angleStepSpeed;
    bossEmitter.angleStepAcceleration = angleStepAcceleration;
    bossEmitter.sourceOrbitRadius = sourceOrbitRadius;
    bossEmitter.sourceOrbitAngle = sourceOrbitAngle;
    bossEmitter.sourceOrbitSpeed = sourceOrbitSpeed;
    bossEmitter.fireBackwardAlongSourceTangent = fireBackwardAlongSourceTangent;
    bossEmitters.push_back(std::move(bossEmitter));
}

void PlayState::updateBossEmitters(float dt)
{
    for (auto& bossEmitter : bossEmitters)
    {
        const bool active = bossPhaseActive
            && bossEnemy.isAttackable()
            && !bossStartConfirmationActive
            && !gameClearActive
            && bossPhaseDelayTimer <= 0.0f
            && bossPhaseTime <= bossEmitter.endTime;
        bossEmitter.emitter.setEnabled(active);

        if (active && bossEmitter.spinAcceleration != 0.0f)
        {
            bossEmitter.spinSpeed += bossEmitter.spinAcceleration * dt;
        }

        if (bossEmitter.spinSpeed != 0.0f)
        {
            bossEmitter.spinAngle += bossEmitter.spinSpeed * dt;
            bossEmitter.emitter.setDirectionDegrees(bossEmitter.spinAngle);
        }

        if (active && bossEmitter.angleStepAcceleration != 0.0f)
        {
            bossEmitter.angleStepSpeed += bossEmitter.angleStepAcceleration * dt;
        }

        if (bossEmitter.angleStepSpeed != 0.0f)
        {
            bossEmitter.angleStepDegrees = std::clamp(
                bossEmitter.angleStepDegrees + bossEmitter.angleStepSpeed * dt,
                1.0f,
                18.0f);
            bossEmitter.emitter.setAngleStepDegrees(bossEmitter.angleStepDegrees);
        }

        if (bossEmitter.sourceOrbitRadius > 0.0f)
        {
            bossEmitter.sourceOrbitAngle += bossEmitter.sourceOrbitSpeed * dt;
            const float radians = bossEmitter.sourceOrbitAngle * 3.14159265358979323846f / 180.0f;
            bossEmitter.emitter.setSourceOffset({
                std::sin(radians) * bossEmitter.sourceOrbitRadius,
                -std::cos(radians) * bossEmitter.sourceOrbitRadius
            });

            if (bossEmitter.fireBackwardAlongSourceTangent)
            {
                const float backwardTangentAngle = bossEmitter.sourceOrbitSpeed >= 0.0f
                    ? bossEmitter.sourceOrbitAngle + 270.0f
                    : bossEmitter.sourceOrbitAngle + 90.0f;
                bossEmitter.emitter.setDirectionDegrees(backwardTangentAngle);
            }
        }

        bossEmitter.emitter.update(dt, player.hitboxCenter());
    }
}

void PlayState::renderBossHud(sf::RenderWindow& window) const
{
    if (!hasInfoFont || currentBossPhaseIndex >= bossPhases.size())
    {
        return;
    }

    const BossPhase& phase = bossPhases[currentBossPhaseIndex];
    const float remaining = std::max(0.0f, bossPhaseTimeLimit - bossPhaseTime);
    const bool showPhaseTimer = bossPhaseActive
        && !bossBattleFinished
        && !bossStartConfirmationActive
        && !gameClearActive
        && bossPhaseDelayTimer <= 0.0f;

    if (showPhaseTimer)
    {
        std::ostringstream timerStream;
        timerStream << std::fixed << std::setprecision(1) << remaining;
        sf::Text timerText(infoFont, timerStream.str(), 28);
        timerText.setOrigin({ timerText.getLocalBounds().size.x * 0.5f, 0.0f });
        timerText.setPosition({
            Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
            Constants::PlayAreaTop + 12.0f
        });
        timerText.setFillColor(remaining <= 10.0f
            ? sf::Color(255, 80, 72)
            : sf::Color(245, 248, 255));
        timerText.setOutlineColor(remaining <= 10.0f
            ? sf::Color(80, 0, 0)
            : sf::Color(25, 30, 55));
        timerText.setOutlineThickness(3.0f);
        window.draw(timerText);
    }

    const bool spellPhase = phase.kind == BossPhaseKind::Spell
        || phase.kind == BossPhaseKind::LastSpell;
    if (spellPhase)
    {
        const float rightX = Constants::PlayAreaLeft + Constants::PlayAreaWidth - 12.0f;
        const std::optional<std::size_t> spellIndex = bossSpellIndex(currentBossPhaseIndex);

        const sf::String phaseTitle = currentBossPhaseIndex == 1
            ? sf::String(U"小弹「寸土幻庭」")
            : currentBossPhaseIndex == 3
                ? sf::String(U"针符「十芒流玉」")
            : currentBossPhaseIndex == 5
                ? sf::String(U"槌符「大小颠倒之梦」")
                : currentBossPhaseIndex == 7
                    ? sf::String(U"槌符「地底的一寸国」")
                : currentBossPhaseIndex == 8
                    ? sf::String(U"「最后的一寸法师」")
                    : sf::String(phase.title);
        const sf::Font& titleFont = hasSpellTitleFont ? spellTitleFont : infoFont;
        sf::Text titleText(titleFont, phaseTitle, 18);
        titleText.setOrigin({ titleText.getLocalBounds().size.x, 0.0f });
        titleText.setPosition({
            rightX - 2.0f,
            Constants::PlayAreaTop + 8.0f
        });
        titleText.setFillColor(sf::Color(255, 235, 250));
        titleText.setOutlineColor(sf::Color(65, 20, 70));
        titleText.setOutlineThickness(2.0f);
        window.draw(titleText);

        const std::string history = spellIndex
            ? SaveData::historyText(*spellIndex)
            : "00/00";
        const std::string bonusValueText = spellBonusFailed
            ? "Failed"
            : std::to_string(spellBonusValue);
        const float infoY = Constants::PlayAreaTop + 34.0f;
        const sf::Color labelColor(90, 230, 255);
        const sf::Color valueColor(245, 248, 255);
        const sf::Color outlineColor(20, 35, 55);

        sf::Text historyValueText(infoFont, history, 18);
        historyValueText.setOrigin({ historyValueText.getLocalBounds().size.x, 0.0f });
        historyValueText.setPosition({ rightX, infoY });
        historyValueText.setFillColor(valueColor);
        historyValueText.setOutlineColor(outlineColor);
        historyValueText.setOutlineThickness(2.0f);
        window.draw(historyValueText);

        sf::Text historyLabelText(infoFont, "History ", 18);
        historyLabelText.setOrigin({ historyLabelText.getLocalBounds().size.x, 0.0f });
        historyLabelText.setPosition({
            rightX - historyValueText.getLocalBounds().size.x - 4.0f,
            infoY
        });
        historyLabelText.setFillColor(labelColor);
        historyLabelText.setOutlineColor(outlineColor);
        historyLabelText.setOutlineThickness(2.0f);
        window.draw(historyLabelText);

        sf::Text bonusValueTextObject(infoFont, bonusValueText, 18);
        bonusValueTextObject.setOrigin({ bonusValueTextObject.getLocalBounds().size.x, 0.0f });
        bonusValueTextObject.setPosition({
            historyLabelText.getPosition().x - historyLabelText.getLocalBounds().size.x - 34.0f,
            infoY
        });
        bonusValueTextObject.setFillColor(valueColor);
        bonusValueTextObject.setOutlineColor(outlineColor);
        bonusValueTextObject.setOutlineThickness(2.0f);
        window.draw(bonusValueTextObject);

        sf::Text bonusLabelText(infoFont, "Bonus ", 18);
        bonusLabelText.setOrigin({ bonusLabelText.getLocalBounds().size.x, 0.0f });
        bonusLabelText.setPosition({
            bonusValueTextObject.getPosition().x - bonusValueTextObject.getLocalBounds().size.x - 4.0f,
            infoY
        });
        bonusLabelText.setFillColor(labelColor);
        bonusLabelText.setOutlineColor(outlineColor);
        bonusLabelText.setOutlineThickness(2.0f);
        window.draw(bonusLabelText);
    }

    if (spellResultTimer > 0.0f && !spellResultText.empty())
    {
        sf::Text resultText(infoFont, spellResultText, 25);
        resultText.setOrigin({ resultText.getLocalBounds().size.x * 0.5f, 0.0f });
        resultText.setPosition({
            Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
            Constants::PlayAreaTop + 104.0f
        });
        resultText.setFillColor(spellResultScore > 0
            ? sf::Color(255, 245, 190)
            : sf::Color(210, 210, 220));
        resultText.setOutlineColor(sf::Color(35, 30, 50));
        resultText.setOutlineThickness(3.0f);
        window.draw(resultText);

        if (spellResultScore > 0)
        {
            std::ostringstream scoreStream;
            scoreStream << spellResultScore;
            sf::Text scoreText(infoFont, scoreStream.str(), 21);
            scoreText.setOrigin({ scoreText.getLocalBounds().size.x * 0.5f, 0.0f });
            scoreText.setPosition({
                Constants::PlayAreaLeft + Constants::PlayAreaWidth * 0.5f,
                Constants::PlayAreaTop + 135.0f
            });
            scoreText.setFillColor(sf::Color(255, 245, 210));
            scoreText.setOutlineColor(sf::Color(35, 30, 50));
            scoreText.setOutlineThickness(2.0f);
            window.draw(scoreText);
        }
    }
}

void PlayState::renderBossEmitters(sf::RenderWindow& window) const
{
    for (const auto& bossEmitter : bossEmitters)
    {
        bossEmitter.emitter.render(window);
    }
}

void PlayState::renderFourthSpellFixedBullets(sf::RenderWindow& window) const
{
    const sf::View previousView = window.getView();
    window.setView(playAreaClipView());
    for (const FourthSpellFixedBullet& fixedBullet : fourthSpellFixedBullets)
    {
        if (fixedBullet.visible)
        {
            fixedBullet.bullet.render(window);
        }
    }
    window.setView(previousView);
}

void PlayState::renderFourthSpellMovingOrbs(sf::RenderWindow& window) const
{
    const sf::View previousView = window.getView();
    window.setView(playAreaClipView());
    for (const FourthSpellMovingOrb& orb : fourthSpellMovingOrbs)
    {
        orb.bullet.render(window);
    }
    window.setView(previousView);
}

void PlayState::renderFourthSpellBloomSources(sf::RenderWindow& window) const
{
    const sf::View previousView = window.getView();
    window.setView(playAreaClipView());
    for (const FourthSpellBloomSource& source : fourthSpellBloomSources)
    {
        if (!source.waitingToBloom)
        {
            source.marker.render(window);
        }
    }
    window.setView(previousView);
}

void PlayState::spawnLargeFairy(sf::Vector2f waitPosition, float waitDuration)
{
    largeFairies.emplace_back(waitPosition, 0.0f, waitDuration);
}

void PlayState::spawnSmallFairy(std::size_t colorIndex, sf::Vector2f waitPosition)
{
    smallFairies.emplace_back(colorIndex, waitPosition);
}

void PlayState::spawnSmallFairy(std::size_t colorIndex,
                                sf::Vector2f waitPosition,
                                float waitDuration,
                                bool enterFromLeft)
{
    smallFairies.emplace_back(colorIndex, waitPosition, waitDuration, enterFromLeft);
}

void PlayState::spawnWisp(std::size_t colorIndex, float pathY)
{
    wispEnemies.emplace_back(colorIndex, pathY, 0.0f);
}

void PlayState::spawnWisp(std::size_t colorIndex, sf::Vector2f appearPosition, float lifeDuration)
{
    wispEnemies.emplace_back(colorIndex, appearPosition, 0.0f, lifeDuration);
}

void PlayState::spawnYinYang(std::size_t colorIndex, float pathY)
{
    yinYangEnemies.emplace_back(colorIndex, pathY, 0.0f);
}

void PlayState::spawnYinYang(std::size_t colorIndex, sf::Vector2f hoverPosition, float lifeDuration)
{
    yinYangEnemies.emplace_back(colorIndex, hoverPosition, 0.0f, lifeDuration);
}

void PlayState::addStageEmitter(StageEnemyKind kind,
                                std::size_t enemyIndex,
                                const BulletEmitterConfig& config,
                                float duration,
                                float spinSpeed,
                                float spinAcceleration)
{
    StageEmitter stageEmitter;
    stageEmitter.emitter.setConfig(config);
    stageEmitter.emitter.bindTo([this, kind, enemyIndex]()
    {
        return stageEnemyPosition(kind, enemyIndex);
    });
    stageEmitter.enemyKind = kind;
    stageEmitter.enemyIndex = enemyIndex;
    stageEmitter.startTime = stageTime;
    stageEmitter.endTime = stageTime + duration;
    stageEmitter.spinSpeed = spinSpeed;
    stageEmitter.spinAcceleration = spinAcceleration;
    stageEmitter.spinAngle = config.directionDegrees;
    stageEmitters.push_back(std::move(stageEmitter));
}

void PlayState::addFreeStageEmitter(sf::Vector2f position,
                                    sf::Vector2f velocity,
                                    const BulletEmitterConfig& config,
                                    float duration,
                                    float spinSpeed,
                                    bool clearBulletsOnEnd)
{
    FreeStageEmitter freeEmitter;
    freeEmitter.sharedPosition = std::make_shared<sf::Vector2f>(position);
    freeEmitter.position = position;
    freeEmitter.velocity = velocity;
    freeEmitter.endTime = stageTime + duration;
    freeEmitter.spinSpeed = spinSpeed;
    freeEmitter.spinAngle = config.directionDegrees;
    freeEmitter.clearBulletsOnEnd = clearBulletsOnEnd;
    freeEmitter.clearedOnEnd = false;
    freeEmitter.emitter.setConfig(config);
    freeEmitter.emitter.bindTo([position = freeEmitter.sharedPosition]()
    {
        return position ? *position : sf::Vector2f{ -10000.0f, -10000.0f };
    });
    freeStageEmitters.push_back(std::move(freeEmitter));
}

void PlayState::updateStageEmitters(float dt)
{
    for (auto& stageEmitter : stageEmitters)
    {
        const bool active = stageTime <= stageEmitter.endTime
            && stageEnemyAttackable(stageEmitter.enemyKind, stageEmitter.enemyIndex);
        stageEmitter.emitter.setEnabled(active);

        if (active && stageEmitter.spinAcceleration != 0.0f)
        {
            stageEmitter.spinSpeed += stageEmitter.spinAcceleration * dt;
        }

        if (stageEmitter.spinSpeed != 0.0f)
        {
            stageEmitter.spinAngle += stageEmitter.spinSpeed * dt;
            stageEmitter.emitter.setDirectionDegrees(stageEmitter.spinAngle);
        }

        stageEmitter.emitter.update(dt, player.hitboxCenter());
    }
}

void PlayState::updateFreeStageEmitters(float dt)
{
    for (auto& freeEmitter : freeStageEmitters)
    {
        const bool active = stageTime <= freeEmitter.endTime;
        freeEmitter.emitter.setEnabled(active);

        if (!active && freeEmitter.clearBulletsOnEnd && !freeEmitter.clearedOnEnd)
        {
            // 4非激光碰到底边后转化为小玉，原激光需要立刻消失。
            freeEmitter.emitter.clearBullets();
            freeEmitter.clearedOnEnd = true;
        }

        if (active)
        {
            // 自由发弹源像被敌人“射出”一样移动，子弹仍由 BulletEmitter 统一管理。
            freeEmitter.position += freeEmitter.velocity * dt;
            if (freeEmitter.sharedPosition)
            {
                *freeEmitter.sharedPosition = freeEmitter.position;
            }
        }

        if (freeEmitter.spinSpeed != 0.0f)
        {
            freeEmitter.spinAngle += freeEmitter.spinSpeed * dt;
            freeEmitter.emitter.setDirectionDegrees(freeEmitter.spinAngle);
        }

        freeEmitter.emitter.update(dt, player.hitboxCenter());
    }
}

void PlayState::updateFourthSpellFixedBullets(float dt)
{
    const bool canReveal = currentBossPhaseIndex != 7 || bossPhaseDelayTimer <= 0.0f;
    for (FourthSpellFixedBullet& fixedBullet : fourthSpellFixedBullets)
    {
        if (canReveal && !fixedBullet.visible && bossPhaseTime >= fixedBullet.revealTime)
        {
            fixedBullet.visible = true;
        }

        if (fixedBullet.visible)
        {
            fixedBullet.bullet.update(dt);
        }
    }

    fourthSpellFixedBullets.erase(
        std::remove_if(
            fourthSpellFixedBullets.begin(),
            fourthSpellFixedBullets.end(),
            [](const FourthSpellFixedBullet& fixedBullet)
            {
                return fixedBullet.visible && !fixedBullet.bullet.isActive();
            }),
        fourthSpellFixedBullets.end());
}

void PlayState::updateFourthSpellMovingOrbs(float dt)
{
    constexpr float SplitDelay = 2.25f;
    constexpr float TangentPush = 104.0f;
    constexpr float SlowRingDeceleration = 6.0f;
    constexpr float SlowRingSpeedFloor = 162.0f;

    for (FourthSpellMovingOrb& orb : fourthSpellMovingOrbs)
    {
        orb.age += dt;
        if (orb.age >= SplitDelay)
        {
            if (orb.ringIndex == 0)
            {
                orb.fallSpeed = std::max(SlowRingSpeedFloor, orb.fallSpeed - SlowRingDeceleration * dt);
            }
            const sf::Vector2f radial = directionVector(orb.angleDegrees);
            const sf::Vector2f tangent = {
                radial.y * (orb.ringIndex == 0 ? 1.0f : -1.0f),
                -radial.x * (orb.ringIndex == 0 ? 1.0f : -1.0f)
            };
            const sf::Vector2f velocity = radial * orb.fallSpeed + tangent * TangentPush;
            orb.bullet.setVelocity(velocity);
        }

        orb.bullet.update(dt);
    }

    fourthSpellMovingOrbs.erase(
        std::remove_if(
            fourthSpellMovingOrbs.begin(),
            fourthSpellMovingOrbs.end(),
            [](const FourthSpellMovingOrb& orb)
            {
                return !orb.bullet.isActive();
            }),
        fourthSpellMovingOrbs.end());
}

void PlayState::updateFourthSpellBloomSources(float dt)
{
    std::vector<FourthSpellBloomSource> pending;
    pending.reserve(fourthSpellBloomSources.size());

    for (FourthSpellBloomSource& source : fourthSpellBloomSources)
    {
        if (bossPhaseTime >= source.triggerTime)
        {
            if (!source.waitingToBloom)
            {
                BulletEmitterConfig stoppedSource = fixedConfig(
                    BulletType::LightOrb,
                    6,
                    11,
                    0.0f,
                    0.0f,
                    0.01f,
                    99.0f,
                    2.3f);
                stoppedSource.maxFireCount = 1;
                stoppedSource.alignBulletToVelocity = false;
                addFreeStageEmitter(source.marker.position(), { 0.0f, 0.0f }, stoppedSource, 2.5f, 0.0f, true);

                source.velocity = { 0.0f, 0.0f };
                source.triggerTime = bossPhaseTime + 2.5f;
                source.waitingToBloom = true;
                source.marker.setVelocity({ 0.0f, 0.0f });
                pending.push_back(source);
                continue;
            }

            const sf::Vector2f position = source.marker.position();
            BulletEmitterConfig bloom = fixedConfig(
                BulletType::LightOrb,
                6,
                11,
                randomFloat(0.0f, 360.0f),
                360.0f / 11.0f,
                188.0f,
                99.0f,
                2.3f);
            bloom.maxFireCount = 1;
            bloom.randomBulletJitterDegrees = 20.0f;
            bloom.alignBulletToVelocity = false;
            addFreeStageEmitter(position, { 0.0f, 0.0f }, bloom, 0.05f);
            continue;
        }

        source.marker.setPosition(source.marker.position() + source.velocity * dt);
        source.marker.setVelocity(source.velocity);
        source.marker.update(0.0f);
        pending.push_back(source);
    }

    fourthSpellBloomSources = std::move(pending);
}

void PlayState::renderStageEmitters(sf::RenderWindow& window) const
{
    for (const auto& stageEmitter : stageEmitters)
    {
        stageEmitter.emitter.render(window);
    }
}

void PlayState::renderFreeStageEmitters(sf::RenderWindow& window) const
{
    for (const auto& freeEmitter : freeStageEmitters)
    {
        freeEmitter.emitter.render(window);
    }
}

sf::Vector2f PlayState::stageEnemyPosition(StageEnemyKind kind, std::size_t index) const
{
    if (kind == StageEnemyKind::LargeFairy && index < largeFairies.size())
    {
        return largeFairies[index].position();
    }
    if (kind == StageEnemyKind::SmallFairy && index < smallFairies.size())
    {
        return smallFairies[index].position();
    }
    if (kind == StageEnemyKind::Wisp && index < wispEnemies.size())
    {
        return wispEnemies[index].position();
    }
    if (kind == StageEnemyKind::YinYang && index < yinYangEnemies.size())
    {
        return yinYangEnemies[index].position();
    }

    return { -10000.0f, -10000.0f };
}

bool PlayState::stageEnemyAttackable(StageEnemyKind kind, std::size_t index) const
{
    if (kind == StageEnemyKind::LargeFairy && index < largeFairies.size())
    {
        return largeFairies[index].isAttackable();
    }
    if (kind == StageEnemyKind::SmallFairy && index < smallFairies.size())
    {
        return smallFairies[index].isAttackable();
    }
    if (kind == StageEnemyKind::Wisp && index < wispEnemies.size())
    {
        return wispEnemies[index].isAttackable();
    }
    if (kind == StageEnemyKind::YinYang && index < yinYangEnemies.size())
    {
        return yinYangEnemies[index].isAttackable();
    }

    return false;
}

std::optional<std::pair<PlayState::StageEnemyKind, std::size_t>> PlayState::firstAttackableStageEnemy() const
{
    for (std::size_t i = 0; i < largeFairies.size(); ++i)
    {
        if (largeFairies[i].isAttackable())
        {
            return std::make_pair(StageEnemyKind::LargeFairy, i);
        }
    }

    for (std::size_t i = 0; i < smallFairies.size(); ++i)
    {
        if (smallFairies[i].isAttackable())
        {
            return std::make_pair(StageEnemyKind::SmallFairy, i);
        }
    }

    for (std::size_t i = 0; i < wispEnemies.size(); ++i)
    {
        if (wispEnemies[i].isAttackable())
        {
            return std::make_pair(StageEnemyKind::Wisp, i);
        }
    }

    for (std::size_t i = 0; i < yinYangEnemies.size(); ++i)
    {
        if (yinYangEnemies[i].isAttackable())
        {
            return std::make_pair(StageEnemyKind::YinYang, i);
        }
    }

    return std::nullopt;
}

void PlayState::damageStageEnemy(StageEnemyKind kind, std::size_t index, float damage)
{
    if (kind == StageEnemyKind::LargeFairy)
    {
        damageLargeFairy(index, damage);
    }
    else if (kind == StageEnemyKind::SmallFairy)
    {
        damageSmallFairy(index, damage);
    }
    else if (kind == StageEnemyKind::Wisp)
    {
        damageWispEnemy(index, damage);
    }
    else
    {
        damageYinYangEnemy(index, damage);
    }
}

void PlayState::damageLargeFairy(std::size_t index, float damage)
{
    if (index >= largeFairies.size())
    {
        return;
    }

    SoundManager::play(SoundEffect::EnemyHit, 0.03f);

    if (largeFairies[index].takeDamage(damage))
    {
        SoundManager::play(SoundEffect::EnemyBreak);
        // 大型妖精死亡时掉落 12 个蓝点，后续正式敌人也复用这类掉落入口。
        breakEffects.spawn(largeFairies[index].position(), 1.95f, sf::Color(245, 250, 255, 230));
        bluePointManager.spawnBurst(largeFairies[index].position(), LargeFairyBlueDropCount);
    }
}

void PlayState::damageSmallFairy(std::size_t index, float damage)
{
    if (index >= smallFairies.size())
    {
        return;
    }

    SoundManager::play(SoundEffect::EnemyHit, 0.03f);

    if (smallFairies[index].takeDamage(damage))
    {
        SoundManager::play(SoundEffect::EnemyBreak);
        // 小妖精血量较低，死亡后掉落 3 个蓝点。
        breakEffects.spawn(
            smallFairies[index].position(),
            1.15f,
            sf::Color(235, 245, 255, 220));
        bluePointManager.spawnBurst(
            smallFairies[index].position(),
            SmallFairyBlueDropCount);
    }
}

void PlayState::damageWispEnemy(std::size_t index, float damage)
{
    if (index >= wispEnemies.size())
    {
        return;
    }

    SoundManager::play(SoundEffect::EnemyHit, 0.03f);

    if (wispEnemies[index].takeDamage(damage))
    {
        SoundManager::play(SoundEffect::EnemyBreak);
        // 鬼火是薄血轻型敌人，击破后掉落 2 个蓝点。
        breakEffects.spawn(
            wispEnemies[index].position(),
            1.05f,
            sf::Color(220, 245, 255, 210));
        bluePointManager.spawnBurst(
            wispEnemies[index].position(),
            WispBlueDropCount);
    }
}

void PlayState::damageYinYangEnemy(std::size_t index, float damage)
{
    if (index >= yinYangEnemies.size())
    {
        return;
    }

    SoundManager::play(SoundEffect::EnemyHit, 0.03f);

    if (yinYangEnemies[index].takeDamage(damage))
    {
        SoundManager::play(SoundEffect::EnemyBreak);
        // 阴阳玉比小妖精更耐打，击破后固定掉落 4 个蓝点。
        breakEffects.spawn(
            yinYangEnemies[index].position(),
            1.3f,
            sf::Color(245, 245, 255, 225));
        bluePointManager.spawnBurst(
            yinYangEnemies[index].position(),
            YinYangBlueDropCount);
    }
}

void PlayState::damageBoss(float damage)
{
    if (bossStartConfirmationActive || gameClearActive || !bossEnemy.isAttackable())
    {
        return;
    }

    SoundManager::play(SoundEffect::EnemyHit, 0.025f);

    if (bossEnemy.takeDamage(damage))
    {
        const bool finalBossDefeat = currentBossPhaseIndex + 1 >= bossPhases.size();
        SoundManager::play(finalBossDefeat
            ? SoundEffect::BossFinalBreak
            : SoundEffect::EnemyBreak);
        breakEffects.spawn(
            bossEnemy.position(),
            finalBossDefeat ? 3.4f : 2.35f,
            sf::Color(255, 230, 250, 235),
            finalBossDefeat ? 3.2f : 1.0f);
        finishBossPhase(true);
    }
}

void PlayState::updateHighScore()
{
    highScore = SaveData::submitScore(score);
}

bool PlayState::checkPlayerEnemyCollision() const
{
    // Bomb、复活等待、复活上升和无敌闪烁期间都不触发撞敌 MISS。
    if (playerBomb.isActive() || player.isRespawning() || player.isInvincible())
    {
        return false;
    }

    const sf::Vector2f playerCenter = player.hitboxCenter();
    const float playerRadius = player.hitboxRadius();

    if (bossEnemy.isAttackable()
        && Collision::circleCircle(
            playerCenter,
            playerRadius,
            bossEnemy.position(),
            bossEnemy.hitRadius()))
    {
        return true;
    }

    if (largeFairy.isAttackable()
        && Collision::circleCircle(
            playerCenter,
            playerRadius,
            largeFairy.position(),
            largeFairy.hitRadius()))
    {
        return true;
    }

    for (const auto& fairy : largeFairies)
    {
        if (fairy.isAttackable()
            && Collision::circleCircle(
                playerCenter,
                playerRadius,
                fairy.position(),
                fairy.hitRadius()))
        {
            return true;
        }
    }

    for (const auto& fairy : smallFairies)
    {
        if (fairy.isAttackable()
            && Collision::circleCircle(
                playerCenter,
                playerRadius,
                fairy.position(),
                fairy.hitRadius()))
        {
            return true;
        }
    }

    for (const auto& wisp : wispEnemies)
    {
        if (wisp.isAttackable()
            && Collision::circleCircle(
                playerCenter,
                playerRadius,
                wisp.position(),
                wisp.hitRadius()))
        {
            return true;
        }
    }

    for (const auto& yinYang : yinYangEnemies)
    {
        if (yinYang.isAttackable()
            && Collision::circleCircle(
                playerCenter,
                playerRadius,
                yinYang.position(),
                yinYang.hitRadius()))
        {
            return true;
        }
    }

    return false;
}

std::uint32_t PlayState::updateGraze()
{
    // 擦弹只在玩家可正常受击时统计；复活、无敌和 Bomb 中都不刷分。
    if (playerBomb.isActive() || player.isRespawning() || player.isInvincible())
    {
        return 0;
    }

    const sf::Vector2f playerCenter = player.hitboxCenter();
    const float playerRadius = player.hitboxRadius();
    std::uint32_t totalGraze = largeFairyEmitter.updateGraze(
        playerCenter,
        playerRadius,
        GrazeMargin);

    for (auto& stageEmitter : stageEmitters)
    {
        totalGraze += stageEmitter.emitter.updateGraze(
            playerCenter,
            playerRadius,
            GrazeMargin);
    }
    for (auto& freeEmitter : freeStageEmitters)
    {
        totalGraze += freeEmitter.emitter.updateGraze(
            playerCenter,
            playerRadius,
            GrazeMargin);
    }
    for (auto& bossEmitter : bossEmitters)
    {
        totalGraze += bossEmitter.emitter.updateGraze(
            playerCenter,
            playerRadius,
            GrazeMargin);
    }
    for (FourthSpellFixedBullet& fixedBullet : fourthSpellFixedBullets)
    {
        if (fixedBullet.visible
            && fixedBullet.bullet.updateGraze(playerCenter, playerRadius, GrazeMargin))
        {
            ++totalGraze;
        }
    }
    for (FourthSpellMovingOrb& orb : fourthSpellMovingOrbs)
    {
        if (orb.bullet.updateGraze(playerCenter, playerRadius, GrazeMargin))
        {
            ++totalGraze;
        }
    }
    for (FourthSpellBloomSource& source : fourthSpellBloomSources)
    {
        if (source.marker.updateGraze(playerCenter, playerRadius, GrazeMargin))
        {
            ++totalGraze;
        }
    }

    return totalGraze;
}

std::optional<StateID> PlayState::handlePlayerHit()
{
    if (GameSettings::DevPlayerInvincible)
    {
        return std::nullopt;
    }

    // Bomb、复活上升和三秒保护时间内均忽略敌弹碰撞。
    if (playerBomb.isActive() || player.isRespawning() || player.isInvincible())
    {
        return std::nullopt;
    }

    // MISS 后取消现有蓝点的吸附标记，下一条命需要重新越过收取线触发。
    failSpellBonus();
    SoundManager::play(SoundEffect::PlayerDead);
    breakEffects.spawn(player.position(), 1.45f, sf::Color(255, 160, 160, 230));
    bluePointManager.resetAutoCollect();
    largeFairyEmitter.clearBullets();
    for (auto& bossEmitter : bossEmitters)
    {
        bossEmitter.emitter.clearBullets();
    }
    for (auto& stageEmitter : stageEmitters)
    {
        stageEmitter.emitter.clearBullets();
    }
    for (auto& freeEmitter : freeStageEmitters)
    {
        freeEmitter.emitter.clearBullets();
    }
    fourthNonLaserBursts.clear();
    fourthSpellBoundaryBursts.clear();
    fourthSpellMovingOrbs.clear();
    fourthSpellBloomSources.clear();

    if (player.consumeLife())
    {
        player.resetBombs();
        player.beginRespawn();
        return std::nullopt;
    }

    // 没有备用残机时进入现有的死亡结算画面。
    return StateID::GameOver;
}

void PlayState::clearEnemyBulletsIntoPoints()
{
    // Boss 阶段结束时也可直接调用此接口，复用同一套消弹转绿点流程。
    greenPointManager.spawn(largeFairyEmitter.destroyBulletsInPlayArea());
    for (auto& stageEmitter : stageEmitters)
    {
        greenPointManager.spawn(stageEmitter.emitter.destroyBulletsInPlayArea());
    }
    for (auto& freeEmitter : freeStageEmitters)
    {
        greenPointManager.spawn(freeEmitter.emitter.destroyBulletsInPlayArea());
    }
    for (auto& bossEmitter : bossEmitters)
    {
        greenPointManager.spawn(bossEmitter.emitter.destroyBulletsInPlayArea());
    }
    fourthNonLaserBursts.clear();
    clearFourthSpellSpecialBulletsIntoPoints();
}

void PlayState::clearFourthSpellSpecialBulletsIntoPoints()
{
    fourthSpellBoundaryBursts.clear();

    std::vector<sf::Vector2f> convertedPositions;
    convertedPositions.reserve(
        fourthSpellFixedBullets.size()
        + fourthSpellMovingOrbs.size()
        + fourthSpellBloomSources.size());

    const auto inPlayArea = [](sf::Vector2f position)
    {
        return position.x >= Constants::PlayAreaLeft
            && position.x <= Constants::PlayAreaLeft + Constants::PlayAreaWidth
            && position.y >= Constants::PlayAreaTop
            && position.y <= Constants::PlayAreaTop + Constants::PlayAreaHeight;
    };

    for (const FourthSpellFixedBullet& fixedBullet : fourthSpellFixedBullets)
    {
        const sf::Vector2f position = fixedBullet.bullet.position();
        if (fixedBullet.visible && inPlayArea(position))
        {
            convertedPositions.push_back(position);
        }
    }
    fourthSpellFixedBullets.clear();

    for (const FourthSpellMovingOrb& orb : fourthSpellMovingOrbs)
    {
        const sf::Vector2f position = orb.bullet.position();
        if (inPlayArea(position))
        {
            convertedPositions.push_back(position);
        }
    }
    fourthSpellMovingOrbs.clear();

    for (const FourthSpellBloomSource& source : fourthSpellBloomSources)
    {
        const sf::Vector2f position = source.marker.position();
        if (inPlayArea(position))
        {
            convertedPositions.push_back(position);
        }
    }
    fourthSpellBloomSources.clear();

    greenPointManager.spawn(convertedPositions);
}

void PlayState::clearEnemyBulletsHitByBomb()
{
    greenPointManager.spawn(
        largeFairyEmitter.destroyBulletsInPlayAreaIf(
            [this](sf::Vector2f position, float radius)
            {
                return playerBomb.hitsCircle(position, radius);
            }));
    for (auto& stageEmitter : stageEmitters)
    {
        greenPointManager.spawn(
            stageEmitter.emitter.destroyBulletsInPlayAreaIf(
                [this](sf::Vector2f position, float radius)
                {
                    return playerBomb.hitsCircle(position, radius);
                }));
    }
    for (auto& freeEmitter : freeStageEmitters)
    {
        greenPointManager.spawn(
            freeEmitter.emitter.destroyBulletsInPlayAreaIf(
                [this](sf::Vector2f position, float radius)
                {
                    return playerBomb.hitsCircle(position, radius);
                }));
    }
    for (auto& bossEmitter : bossEmitters)
    {
        greenPointManager.spawn(
            bossEmitter.emitter.destroyBulletsInPlayAreaIf(
                [this](sf::Vector2f position, float radius)
                {
                    return playerBomb.hitsCircle(position, radius);
                }));
    }
    fourthSpellBoundaryBursts.clear();
    std::vector<sf::Vector2f> destroyedFourthSpellOrbs;
    fourthSpellMovingOrbs.erase(
        std::remove_if(
            fourthSpellMovingOrbs.begin(),
            fourthSpellMovingOrbs.end(),
            [this, &destroyedFourthSpellOrbs](const FourthSpellMovingOrb& orb)
            {
                if (playerBomb.hitsCircle(orb.bullet.position(), orb.bullet.collisionRadius()))
                {
                    destroyedFourthSpellOrbs.push_back(orb.bullet.position());
                    return true;
                }
                return false;
            }),
        fourthSpellMovingOrbs.end());
    greenPointManager.spawn(destroyedFourthSpellOrbs);
    std::vector<sf::Vector2f> destroyedBloomSources;
    fourthSpellBloomSources.erase(
        std::remove_if(
            fourthSpellBloomSources.begin(),
            fourthSpellBloomSources.end(),
            [this, &destroyedBloomSources](const FourthSpellBloomSource& source)
            {
                if (playerBomb.hitsCircle(source.marker.position(), source.marker.collisionRadius()))
                {
                    destroyedBloomSources.push_back(source.marker.position());
                    return true;
                }
                return false;
            }),
        fourthSpellBloomSources.end());
    greenPointManager.spawn(destroyedBloomSources);
}

void PlayState::loadInfoTexture()
{
    const std::array<std::filesystem::path, 3> candidates = {
        "assets/front/front00.png",
        "Emu/assets/front/front00.png",
        "../../Emu/assets/front/front00.png"
    };

    for (const auto& path : candidates)
    {
        if (std::filesystem::exists(path) && infoTexture.loadFromFile(path))
        {
            hasInfoTexture = true;
            infoTexture.setSmooth(false);
            return;
        }
    }
}

void PlayState::loadStageBackgroundTextures()
{
    const std::array<std::filesystem::path, 3> roots = {
        "assets/background/stage",
        "Emu/assets/background/stage",
        "../../Emu/assets/background/stage"
    };
    const std::array<std::filesystem::path, 4> filenames = {
        "stage06f.png",
        "stage06g.png",
        "stage06h.png",
        "stage06i.png"
    };

    stageBackgroundTextures.clear();
    stageBackgroundTextures.reserve(filenames.size());
    for (const auto& filename : filenames)
    {
        for (const auto& root : roots)
        {
            const std::filesystem::path path = root / filename;
            if (!std::filesystem::exists(path))
            {
                continue;
            }

            sf::Texture texture;
            if (texture.loadFromFile(path))
            {
                texture.setSmooth(false);
                stageBackgroundTextures.push_back(std::move(texture));
            }
            break;
        }
    }

    hasStageBackground = !stageBackgroundTextures.empty();
}

void PlayState::renderStageBackground(sf::RenderWindow& window) const
{
    if (!hasStageBackground)
    {
        return;
    }

    const sf::View previousView = window.getView();
    sf::View clippedView = previousView;
    const sf::FloatRect viewport = previousView.getViewport();
    clippedView.setScissor(sf::FloatRect(
        {
            viewport.position.x
                + viewport.size.x * Constants::PlayAreaLeft / Constants::WindowWidth,
            viewport.position.y
                + viewport.size.y * Constants::PlayAreaTop / Constants::WindowHeight
        },
        {
            viewport.size.x * Constants::PlayAreaWidth / Constants::WindowWidth,
            viewport.size.y * Constants::PlayAreaHeight / Constants::WindowHeight
        }));
    window.setView(clippedView);

    const float time = stageTime + bossPhaseTime * 0.35f;
    const std::size_t layerCount = std::min<std::size_t>(stageBackgroundTextures.size(), 2);
    for (std::size_t i = 0; i < layerCount; ++i)
    {
        const sf::Texture& texture = stageBackgroundTextures[i];
        const sf::Vector2u textureSize = texture.getSize();
        if (textureSize.x == 0 || textureSize.y == 0)
        {
            continue;
        }

        const float scale = std::max(
            Constants::PlayAreaWidth / static_cast<float>(textureSize.x),
            Constants::PlayAreaHeight / static_cast<float>(textureSize.y));
        const float scaledWidth = static_cast<float>(textureSize.x) * scale;
        const float scaledHeight = static_cast<float>(textureSize.y) * scale;
        const float speed = 7.0f + static_cast<float>(i) * 3.0f;
        float offsetY = std::fmod(time * speed, scaledHeight);
        const float driftX = i == 0
            ? 0.0f
            : std::sin(time * 0.10f) * 3.0f;

        sf::Sprite sprite(texture);
        sprite.setScale({ scale, scale });
        sprite.setColor(sf::Color(255, 255, 255, static_cast<std::uint8_t>(i == 0 ? 220 : 42)));

        const int extraTiles = scaledHeight < Constants::PlayAreaHeight ? 2 : 1;
        for (int tile = -1; tile <= extraTiles; ++tile)
        {
            const float y = Constants::PlayAreaTop - offsetY + static_cast<float>(tile) * scaledHeight;
            sprite.setPosition({
                Constants::PlayAreaLeft + (Constants::PlayAreaWidth - scaledWidth) * 0.5f + driftX,
                y
            });
            window.draw(sprite);
        }
    }

    sf::RectangleShape veil({ Constants::PlayAreaWidth, Constants::PlayAreaHeight });
    veil.setPosition({ Constants::PlayAreaLeft, Constants::PlayAreaTop });
    veil.setFillColor(sf::Color(4, 6, 16, 92));
    window.draw(veil);

    window.setView(previousView);
}

void PlayState::renderInfoPanel(sf::RenderWindow& window) const
{
    if (!hasInfoFont)
    {
        return;
    }

    const float panelLeft = Constants::PlayAreaLeft
                          + Constants::PlayAreaWidth
                          + Constants::PlayAreaLeft;
    const float labelX = panelLeft + 25.0f;
    const float valueX = panelLeft + 145.0f;
    const float iconX = panelLeft + 105.0f;

    const auto drawText = [this, &window](const std::string& content,
                                          sf::Vector2f position,
                                          unsigned int size,
                                          sf::Color color)
    {
        sf::Text text(infoFont, content, size);
        text.setPosition(position);
        text.setFillColor(color);
        window.draw(text);
    };

    const auto formatScore = [](std::uint32_t value)
    {
        std::ostringstream stream;
        stream << std::setw(9) << std::setfill('0')
               << std::min<std::uint32_t>(value, 999999999u);
        return stream.str();
    };

    drawText("HiScore", { labelX, 54.0f }, 24, sf::Color(245, 210, 125));
    drawText(formatScore(highScore), { valueX, 54.0f }, 25, sf::Color::White);
    drawText("Score", { labelX, 91.0f }, 24, sf::Color(190, 225, 255));
    drawText(formatScore(score), { valueX, 91.0f }, 25, sf::Color::White);

    drawText("Player", { labelX, 157.0f }, 23, sf::Color(255, 145, 205));
    drawText("Bomb", { labelX, 199.0f }, 23, sf::Color(145, 190, 255));

    if (hasInfoTexture)
    {
        const auto drawStock = [this, &window, iconX](float y, int filledCount, int rowTop)
        {
            for (int i = 0; i < StockSlotCount; ++i)
            {
                sf::Sprite icon(infoTexture);
                const int textureLeft = i < filledCount ? FullIconLeft : EmptyIconLeft;
                icon.setTextureRect(sf::IntRect(
                    { textureLeft, rowTop },
                    { InfoIconSize, InfoIconSize }));
                icon.setPosition({ iconX + InfoIconStep * static_cast<float>(i), y });
                icon.setScale({ InfoIconScale, InfoIconScale });
                window.draw(icon);
            }
        };

        drawStock(154.0f, player.lifeCount(), HeartIconTop);
        drawStock(202.0f, player.bombCount(), StarIconTop);
    }

    drawText("Graze", { labelX, 272.0f }, 23, sf::Color(220, 170, 255));
    drawText(std::to_string(grazeCount), { valueX, 272.0f }, 24, sf::Color::White);
    drawText("Point", { labelX, 312.0f }, 23, sf::Color(125, 215, 255));
    const std::uint32_t pointTarget = PointTargets[std::min(
        nextPointTargetIndex,
        PointTargets.size() - 1)];
    drawText(
        std::to_string(pointCount) + "/" + std::to_string(pointTarget),
        { valueX, 312.0f },
        24,
        sf::Color::White);
}

void PlayState::addPointItems(std::uint32_t amount)
{
    // 得点累计封顶 9999；跨过前三个目标时，每个目标只奖励一次残机。
    pointCount = std::min<std::uint32_t>(pointCount + amount, PointTargets.back());

    while (nextPointTargetIndex < PointLifeRewardCount
           && pointCount >= PointTargets[nextPointTargetIndex])
    {
        player.addLife();
        ++nextPointTargetIndex;
    }
}
