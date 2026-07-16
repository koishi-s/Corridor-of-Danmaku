#pragma once

#include "../core/GameState.h"
#include "../entities/BossEnemy.h"
#include "../entities/BluePointManager.h"
#include "../entities/BreakEffectManager.h"
#include "../entities/BulletEmitter.h"
#include "../entities/GreenPointManager.h"
#include "../entities/LargeFairyEnemy.h"
#include "../entities/Player.h"
#include "../entities/PlayerBomb.h"
#include "../entities/PlayerWeapon.h"
#include "../entities/SmallFairyEnemy.h"
#include "../entities/WispEnemy.h"
#include "../entities/YinYangEnemy.h"

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

class PlayState : public GameState
{
public:
    PlayState();

    std::optional<StateID> handleEvent(const sf::Event& event) override;
    std::optional<StateID> update(float dt) override;
    void render(sf::RenderWindow& window) override;

private:
    enum class StageEnemyKind
    {
        LargeFairy,
        SmallFairy,
        Wisp,
        YinYang
    };

    struct StageEmitter
    {
        BulletEmitter emitter;
        StageEnemyKind enemyKind;
        std::size_t enemyIndex;
        float startTime;
        float endTime;
        float spinSpeed;
        float spinAcceleration;
        float spinAngle;
    };

    struct FreeStageEmitter
    {
        BulletEmitter emitter;
        std::shared_ptr<sf::Vector2f> sharedPosition;
        sf::Vector2f position;
        sf::Vector2f velocity;
        float endTime;
        float spinSpeed;
        float spinAngle;
        bool clearBulletsOnEnd;
        bool clearedOnEnd;
    };

    enum class BossPhaseKind
    {
        Normal,
        Spell,
        LastSpell
    };

    struct BossPhase
    {
        BossPhaseKind kind;
        std::string title;
        float health;
        float timeLimit;
        BossEnemy::MotionMode motionMode;
    };

    struct BossEmitter
    {
        BulletEmitter emitter;
        float endTime;
        float spinSpeed;
        float spinAcceleration;
        float spinAngle;
        float angleStepDegrees;
        float angleStepSpeed;
        float angleStepAcceleration;
        float sourceOrbitRadius;
        float sourceOrbitAngle;
        float sourceOrbitSpeed;
        bool fireBackwardAlongSourceTangent;
    };

    struct FourthNonLaserBurst
    {
        float triggerTime;
        sf::Vector2f start;
        sf::Vector2f end;
        sf::Vector2f stoppedCenter;
        float directionDegrees;
        std::size_t colorIndex;
        bool waitingForOrbConversion;
    };

    struct FourthSpellBoundaryBurst
    {
        float triggerTime;
        sf::Vector2f position;
        float inwardDirection;
        bool waitingToBloom;
    };

    struct FourthSpellFixedBullet
    {
        Bullet bullet;
        float revealTime;
        bool visible;
    };

    struct FourthSpellMovingOrb
    {
        Bullet bullet;
        sf::Vector2f center;
        float age;
        int ringIndex;
        float angleDegrees;
        float radius;
        float fallSpeed;
    };

    struct FourthSpellBloomSource
    {
        Bullet marker;
        sf::Vector2f velocity;
        float triggerTime;
        bool waitingToBloom;
    };

    void loadInfoTexture();
    void loadStageBackgroundTextures();
    void renderStageBackground(sf::RenderWindow& window) const;
    void renderInfoPanel(sf::RenderWindow& window) const;
    void renderCollectionBorderLine(sf::RenderWindow& window) const;
    void spawnStageEvents();
    void spawnLargeFairy(sf::Vector2f waitPosition, float waitDuration);
    void spawnSmallFairy(std::size_t colorIndex, sf::Vector2f waitPosition);
    void spawnSmallFairy(std::size_t colorIndex,
                         sf::Vector2f waitPosition,
                         float waitDuration,
                         bool enterFromLeft);
    void spawnWisp(std::size_t colorIndex, float pathY);
    void spawnWisp(std::size_t colorIndex, sf::Vector2f appearPosition, float lifeDuration);
    void spawnYinYang(std::size_t colorIndex, float pathY);
    void spawnYinYang(std::size_t colorIndex, sf::Vector2f hoverPosition, float lifeDuration);
    void addStageEmitter(StageEnemyKind kind,
                         std::size_t enemyIndex,
                         const BulletEmitterConfig& config,
                         float duration,
                         float spinSpeed = 0.0f,
                         float spinAcceleration = 0.0f);
    void addFreeStageEmitter(sf::Vector2f position,
                             sf::Vector2f velocity,
                             const BulletEmitterConfig& config,
                             float duration,
                             float spinSpeed = 0.0f,
                             bool clearBulletsOnEnd = false);
    void setupBossPhases();
    void startBossPhase(std::size_t phaseIndex, float startDelay = 0.0f);
    void updateBossBattle(float dt);
    void finishBossPhase(bool defeatedByPlayer);
    void confirmBossBattleStart();
    void startGameClearSequence();
    void forceGameClear();
    void clearStageActorsAndBullets();
    void renderBossStartPrompt(sf::RenderWindow& window) const;
    void renderGameClearOverlay(sf::RenderWindow& window) const;
    void failSpellBonus();
    void configureLastSpellPattern(std::size_t patternStage);
    void spawnSecondSpellKnifeBurst();
    void spawnThirdSpellInversionBurst();
    void spawnFourthNonLaserVolley();
    void updateFourthNonLaserBursts();
    void spawnFourthSpellFixedField();
    void updateFourthSpellPattern(float dt);
    void spawnFourthSpellTwinRings();
    void spawnFourthSpellBoundFan();
    void updateFourthSpellBoundaryBursts();
    void addBossEmitter(const BulletEmitterConfig& config,
                        float duration,
                        float spinSpeed = 0.0f,
                        float spinAcceleration = 0.0f,
                        float angleStepSpeed = 0.0f,
                        float angleStepAcceleration = 0.0f,
                        float sourceOrbitRadius = 0.0f,
                        float sourceOrbitAngle = 0.0f,
                        float sourceOrbitSpeed = 0.0f,
                        bool fireBackwardAlongSourceTangent = false);
    void updateBossEmitters(float dt);
    void updateStageEmitters(float dt);
    void updateFreeStageEmitters(float dt);
    void updateFourthSpellFixedBullets(float dt);
    void updateFourthSpellMovingOrbs(float dt);
    void updateFourthSpellBloomSources(float dt);
    void renderBossHud(sf::RenderWindow& window) const;
    void renderBossEmitters(sf::RenderWindow& window) const;
    void renderFourthSpellFixedBullets(sf::RenderWindow& window) const;
    void renderFourthSpellMovingOrbs(sf::RenderWindow& window) const;
    void renderFourthSpellBloomSources(sf::RenderWindow& window) const;
    void renderStageEmitters(sf::RenderWindow& window) const;
    void renderFreeStageEmitters(sf::RenderWindow& window) const;
    sf::Vector2f stageEnemyPosition(StageEnemyKind kind, std::size_t index) const;
    bool stageEnemyAttackable(StageEnemyKind kind, std::size_t index) const;
    std::optional<std::pair<StageEnemyKind, std::size_t>> firstAttackableStageEnemy() const;
    void damageStageEnemy(StageEnemyKind kind, std::size_t index, float damage);
    void addPointItems(std::uint32_t amount);
    void damageLargeFairy(std::size_t index, float damage);
    void damageSmallFairy(std::size_t index, float damage);
    void damageWispEnemy(std::size_t index, float damage);
    void damageYinYangEnemy(std::size_t index, float damage);
    void damageBoss(float damage);
    void updateHighScore();
    bool checkPlayerEnemyCollision() const;
    std::optional<StateID> handlePlayerHit();
    std::uint32_t updateGraze();
    void clearEnemyBulletsIntoPoints();
    void clearFourthSpellSpecialBulletsIntoPoints();
    void clearEnemyBulletsHitByBomb();

    // Left play field and right information panel.
    sf::RectangleShape playArea;
    sf::RectangleShape sidePanel;
    Player player;
    PlayerBomb playerBomb;
    PlayerWeapon playerWeapon;
    BossEnemy bossEnemy;
    BreakEffectManager breakEffects;
    LargeFairyEnemy largeFairy;
    BulletEmitter largeFairyEmitter;
    std::vector<BossPhase> bossPhases;
    std::vector<BossEmitter> bossEmitters;
    std::vector<LargeFairyEnemy> largeFairies;
    std::vector<SmallFairyEnemy> smallFairies;
    std::vector<WispEnemy> wispEnemies;
    std::vector<YinYangEnemy> yinYangEnemies;
    std::vector<StageEmitter> stageEmitters;
    std::vector<FreeStageEmitter> freeStageEmitters;
    std::vector<FourthNonLaserBurst> fourthNonLaserBursts;
    std::vector<FourthSpellBoundaryBurst> fourthSpellBoundaryBursts;
    std::vector<FourthSpellFixedBullet> fourthSpellFixedBullets;
    std::vector<FourthSpellMovingOrb> fourthSpellMovingOrbs;
    std::vector<FourthSpellBloomSource> fourthSpellBloomSources;
    GreenPointManager greenPointManager;
    BluePointManager bluePointManager;
    sf::Font infoFont;
    sf::Font spellTitleFont;
    sf::Texture infoTexture;
    std::vector<sf::Texture> stageBackgroundTextures;
    bool hasStageBackground;
    bool hasInfoFont;
    bool hasSpellTitleFont;
    bool hasInfoTexture;
    std::uint32_t highScore;
    std::uint32_t score;
    std::uint32_t grazeCount;
    std::uint32_t pointCount;
    std::size_t nextPointTargetIndex;
    float itemBorderIntroTime;
    float stageTime;
    float bossPhaseTime;
    float bossPhaseTimeLimit;
    float bossPhaseDelayTimer;
    float secondSpellKnifeTimer;
    float fourthSpellAttackTimer;
    float spellResultTimer;
    float bossStartConfirmTimer;
    float gameClearTimer;
    std::uint32_t spellBonusValue;
    std::uint32_t spellResultScore;
    std::uint32_t clearBonusValue;
    std::size_t nextStageEventIndex;
    std::size_t currentBossPhaseIndex;
    std::size_t lastSpellPatternStage;
    std::size_t stageOneYinYangSpawnCount;
    std::size_t fourthSpellAttackIndex;
    bool bossPhaseActive;
    bool bossBattleFinished;
    bool spellBonusFailed;
    bool bombWasActiveLastFrame;
    int timeoutWarningSecond;
    bool bossStartConfirmationActive;
    bool gameClearActive;
    std::string spellResultText;
};
