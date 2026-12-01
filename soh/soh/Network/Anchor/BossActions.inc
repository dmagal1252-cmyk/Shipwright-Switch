// GERADO por tools/gen_boss_table.py a partir de src/overlays/actors/ovl_Boss_*/z_boss_*.c: nao editar a mao.
// Cada chefe: as funcoes de acao (actionFunc) na ordem em que aparecem no codigo-fonte (igual em todas as plataformas).
// A posicao na lista e o numero da fase que o dono da sala manda aos outros aparelhos.

extern "C" {
void BossGoma_Defeated(BossGoma* self, PlayState* play);
void BossGoma_Encounter(BossGoma* self, PlayState* play);
void BossGoma_FloorIdle(BossGoma* self, PlayState* play);
void BossGoma_CeilingIdle(BossGoma* self, PlayState* play);
void BossGoma_FallJump(BossGoma* self, PlayState* play);
void BossGoma_FallStruckDown(BossGoma* self, PlayState* play);
void BossGoma_CeilingSpawnGohmas(BossGoma* self, PlayState* play);
void BossGoma_CeilingPrepareSpawnGohmas(BossGoma* self, PlayState* play);
void BossGoma_WallClimb(BossGoma* self, PlayState* play);
void BossGoma_CeilingMoveToCenter(BossGoma* self, PlayState* play);
void BossGoma_FloorMain(BossGoma* self, PlayState* play);
void BossGoma_FloorLand(BossGoma* self, PlayState* play);
void BossGoma_FloorLandStruckDown(BossGoma* self, PlayState* play);
void BossGoma_FloorStunned(BossGoma* self, PlayState* play);
void BossGoma_FloorAttackPosture(BossGoma* self, PlayState* play);
void BossGoma_FloorPrepareAttack(BossGoma* self, PlayState* play);
void BossGoma_FloorAttack(BossGoma* self, PlayState* play);
void BossGoma_FloorDamaged(BossGoma* self, PlayState* play);
void BossDodongo_IntroCutscene(BossDodongo* self, PlayState* play);
void BossDodongo_Damaged(BossDodongo* self, PlayState* play);
void BossDodongo_Explode(BossDodongo* self, PlayState* play);
void BossDodongo_Walk(BossDodongo* self, PlayState* play);
void BossDodongo_Roll(BossDodongo* self, PlayState* play);
void BossDodongo_BlowFire(BossDodongo* self, PlayState* play);
void BossDodongo_Inhale(BossDodongo* self, PlayState* play);
void BossDodongo_LayDown(BossDodongo* self, PlayState* play);
void BossDodongo_Vulnerable(BossDodongo* self, PlayState* play);
void BossDodongo_GetUp(BossDodongo* self, PlayState* play);
void BossDodongo_DeathCutscene(BossDodongo* self, PlayState* play);
void BossVa_BodyIntro(BossVa* self, PlayState* play);
void BossVa_BodyPhase1(BossVa* self, PlayState* play);
void BossVa_BodyPhase2(BossVa* self, PlayState* play);
void BossVa_BodyPhase3(BossVa* self, PlayState* play);
void BossVa_BodyPhase4(BossVa* self, PlayState* play);
void BossVa_BodyDeath(BossVa* self, PlayState* play);
void BossVa_SupportIntro(BossVa* self, PlayState* play);
void BossVa_SupportAttached(BossVa* self, PlayState* play);
void BossVa_SupportCut(BossVa* self, PlayState* play);
void BossVa_Stump(BossVa* self, PlayState* play);
void BossVa_ZapperIntro(BossVa* self, PlayState* play);
void BossVa_ZapperAttack(BossVa* self, PlayState* play);
void BossVa_ZapperDamaged(BossVa* self, PlayState* play);
void BossVa_ZapperDeath(BossVa* self, PlayState* play);
void BossVa_ZapperEnraged(BossVa* self, PlayState* play);
void BossVa_ZapperHold(BossVa* self, PlayState* play);
void BossVa_BariIntro(BossVa* self, PlayState* play);
void BossVa_BariPhase3Attack(BossVa* self, PlayState* play);
void BossVa_BariPhase2Attack(BossVa* self, PlayState* play);
void BossVa_BariPhase3Stunned(BossVa* self, PlayState* play);
void BossVa_BariDeath(BossVa* self, PlayState* play);
void BossVa_Door(BossVa* self, PlayState* play);
void BossFd_Wait(BossFd* self, PlayState* play);
void BossFd_Fly(BossFd* self, PlayState* play);
void BossFd2_Wait(BossFd2* self, PlayState* play);
void BossFd2_Emerge(BossFd2* self, PlayState* play);
void BossFd2_Idle(BossFd2* self, PlayState* play);
void BossFd2_Burrow(BossFd2* self, PlayState* play);
void BossFd2_BreatheFire(BossFd2* self, PlayState* play);
void BossFd2_ClawSwipe(BossFd2* self, PlayState* play);
void BossFd2_Vulnerable(BossFd2* self, PlayState* play);
void BossFd2_Damaged(BossFd2* self, PlayState* play);
void BossFd2_Death(BossFd2* self, PlayState* play);
void BossMo_Tentacle(BossMo* self, PlayState* play);
void BossSst_HeadLurk(BossSst* self, PlayState* play);
void BossSst_HeadIntro(BossSst* self, PlayState* play);
void BossSst_HeadWait(BossSst* self, PlayState* play);
void BossSst_HeadNeutral(BossSst* self, PlayState* play);
void BossSst_HeadDamagedHand(BossSst* self, PlayState* play);
void BossSst_HeadReadyCharge(BossSst* self, PlayState* play);
void BossSst_HeadCharge(BossSst* self, PlayState* play);
void BossSst_HeadEndCharge(BossSst* self, PlayState* play);
void BossSst_HeadFrozenHand(BossSst* self, PlayState* play);
void BossSst_HeadUnfreezeHand(BossSst* self, PlayState* play);
void BossSst_HeadStunned(BossSst* self, PlayState* play);
void BossSst_HeadVulnerable(BossSst* self, PlayState* play);
void BossSst_HeadDamage(BossSst* self, PlayState* play);
void BossSst_HeadRecover(BossSst* self, PlayState* play);
void BossSst_HeadDeath(BossSst* self, PlayState* play);
void BossSst_HeadThrash(BossSst* self, PlayState* play);
void BossSst_HeadDarken(BossSst* self, PlayState* play);
void BossSst_HeadFall(BossSst* self, PlayState* play);
void BossSst_HeadMelt(BossSst* self, PlayState* play);
void BossSst_HeadFinish(BossSst* self, PlayState* play);
void BossSst_HandWait(BossSst* self, PlayState* play);
void BossSst_HandDownbeat(BossSst* self, PlayState* play);
void BossSst_HandDownbeatEnd(BossSst* self, PlayState* play);
void BossSst_HandOffbeat(BossSst* self, PlayState* play);
void BossSst_HandOffbeatEnd(BossSst* self, PlayState* play);
void BossSst_HandEndSlam(BossSst* self, PlayState* play);
void BossSst_HandRetreat(BossSst* self, PlayState* play);
void BossSst_HandReadySlam(BossSst* self, PlayState* play);
void BossSst_HandSlam(BossSst* self, PlayState* play);
void BossSst_HandReadySweep(BossSst* self, PlayState* play);
void BossSst_HandSweep(BossSst* self, PlayState* play);
void BossSst_HandReadyPunch(BossSst* self, PlayState* play);
void BossSst_HandPunch(BossSst* self, PlayState* play);
void BossSst_HandReadyClap(BossSst* self, PlayState* play);
void BossSst_HandClap(BossSst* self, PlayState* play);
void BossSst_HandEndClap(BossSst* self, PlayState* play);
void BossSst_HandReadyGrab(BossSst* self, PlayState* play);
void BossSst_HandGrab(BossSst* self, PlayState* play);
void BossSst_HandCrush(BossSst* self, PlayState* play);
void BossSst_HandEndCrush(BossSst* self, PlayState* play);
void BossSst_HandSwing(BossSst* self, PlayState* play);
void BossSst_HandReel(BossSst* self, PlayState* play);
void BossSst_HandReadyShake(BossSst* self, PlayState* play);
void BossSst_HandShake(BossSst* self, PlayState* play);
void BossSst_HandReadyCharge(BossSst* self, PlayState* play);
void BossSst_HandStunned(BossSst* self, PlayState* play);
void BossSst_HandDamage(BossSst* self, PlayState* play);
void BossSst_HandThrash(BossSst* self, PlayState* play);
void BossSst_HandDarken(BossSst* self, PlayState* play);
void BossSst_HandFall(BossSst* self, PlayState* play);
void BossSst_HandMelt(BossSst* self, PlayState* play);
void BossSst_HandFinish(BossSst* self, PlayState* play);
void BossSst_HandRecover(BossSst* self, PlayState* play);
void BossSst_HandFrozen(BossSst* self, PlayState* play);
void BossSst_HandReadyBreakIce(BossSst* self, PlayState* play);
void BossSst_HandBreakIce(BossSst* self, PlayState* play);
void BossTw_BlastFire(BossTw* self, PlayState* play);
void BossTw_BlastIce(BossTw* self, PlayState* play);
void BossTw_DeathBall(BossTw* self, PlayState* play);
void BossTw_TurnToPlayer(BossTw* self, PlayState* play);
void BossTw_FlyTo(BossTw* self, PlayState* play);
void BossTw_ShootBeam(BossTw* self, PlayState* play);
void BossTw_FinishBeamShoot(BossTw* self, PlayState* play);
void BossTw_HitByBeam(BossTw* self, PlayState* play);
void BossTw_Laugh(BossTw* self, PlayState* play);
void BossTw_Spin(BossTw* self, PlayState* play);
void BossTw_MergeCS(BossTw* self, PlayState* play);
void BossTw_Wait(BossTw* self, PlayState* play);
void BossTw_TwinrovaMergeCS(BossTw* self, PlayState* play);
void BossTw_DeathCS(BossTw* self, PlayState* play);
void BossTw_CSWait(BossTw* self, PlayState* play);
void BossTw_TwinrovaIntroCS(BossTw* self, PlayState* play);
void BossTw_TwinrovaDeathCS(BossTw* self, PlayState* play);
void BossTw_TwinrovaArriveAtTarget(BossTw* self, PlayState* play);
void BossTw_TwinrovaChargeBlast(BossTw* self, PlayState* play);
void BossTw_TwinrovaShootBlast(BossTw* self, PlayState* play);
void BossTw_TwinrovaDoneBlastShoot(BossTw* self, PlayState* play);
void BossTw_TwinrovaStun(BossTw* self, PlayState* play);
void BossTw_TwinrovaGetUp(BossTw* self, PlayState* play);
void BossTw_TwinrovaFly(BossTw* self, PlayState* play);
void BossTw_TwinrovaSpin(BossTw* self, PlayState* play);
void BossTw_TwinrovaLaugh(BossTw* self, PlayState* play);
void BossGanondrof_Intro(BossGanondrof* self, PlayState* play);
void BossGanondrof_Paintings(BossGanondrof* self, PlayState* play);
void BossGanondrof_Neutral(BossGanondrof* self, PlayState* play);
void BossGanondrof_Throw(BossGanondrof* self, PlayState* play);
void BossGanondrof_Return(BossGanondrof* self, PlayState* play);
void BossGanondrof_Stunned(BossGanondrof* self, PlayState* play);
void BossGanondrof_Block(BossGanondrof* self, PlayState* play);
void BossGanondrof_Charge(BossGanondrof* self, PlayState* play);
void BossGanondrof_Death(BossGanondrof* self, PlayState* play);
void BossGanon_IntroCutscene(BossGanon* self, PlayState* play);
void BossGanon_SetupIntroCutscene(BossGanon* self, PlayState* play);
void BossGanon_DeathAndTowerCutscene(BossGanon* self, PlayState* play);
void BossGanon_SetupTowerCutscene(BossGanon* self, PlayState* play);
void BossGanon_PoundFloor(BossGanon* self, PlayState* play);
void BossGanon_ChargeBigMagic(BossGanon* self, PlayState* play);
void BossGanon_Wait(BossGanon* self, PlayState* play);
void BossGanon_ChargeLightBall(BossGanon* self, PlayState* play);
void BossGanon_PlayTennis(BossGanon* self, PlayState* play);
void BossGanon_Block(BossGanon* self, PlayState* play);
void BossGanon_HitByLightBall(BossGanon* self, PlayState* play);
void BossGanon_Vulnerable(BossGanon* self, PlayState* play);
void BossGanon_Damaged(BossGanon* self, PlayState* play);
void func_808FD5F4(BossGanon2* self, PlayState* play);
void func_808FFEBC(BossGanon2* self, PlayState* play);
void func_808FFDB0(BossGanon2* self, PlayState* play);
void func_808FFFE0(BossGanon2* self, PlayState* play);
void func_80900104(BossGanon2* self, PlayState* play);
void func_8090026C(BossGanon2* self, PlayState* play);
void func_80900344(BossGanon2* self, PlayState* play);
void func_80900650(BossGanon2* self, PlayState* play);
void func_80900890(BossGanon2* self, PlayState* play);
void func_8090120C(BossGanon2* self, PlayState* play);
}

struct BossActionList {
    int actorId;
    void* const* actions;
    int count;
};

static void* const kBossActions_ACTOR_BOSS_GOMA[] = {
    reinterpret_cast<void*>(&BossGoma_Defeated),
    reinterpret_cast<void*>(&BossGoma_Encounter),
    reinterpret_cast<void*>(&BossGoma_FloorIdle),
    reinterpret_cast<void*>(&BossGoma_CeilingIdle),
    reinterpret_cast<void*>(&BossGoma_FallJump),
    reinterpret_cast<void*>(&BossGoma_FallStruckDown),
    reinterpret_cast<void*>(&BossGoma_CeilingSpawnGohmas),
    reinterpret_cast<void*>(&BossGoma_CeilingPrepareSpawnGohmas),
    reinterpret_cast<void*>(&BossGoma_WallClimb),
    reinterpret_cast<void*>(&BossGoma_CeilingMoveToCenter),
    reinterpret_cast<void*>(&BossGoma_FloorMain),
    reinterpret_cast<void*>(&BossGoma_FloorLand),
    reinterpret_cast<void*>(&BossGoma_FloorLandStruckDown),
    reinterpret_cast<void*>(&BossGoma_FloorStunned),
    reinterpret_cast<void*>(&BossGoma_FloorAttackPosture),
    reinterpret_cast<void*>(&BossGoma_FloorPrepareAttack),
    reinterpret_cast<void*>(&BossGoma_FloorAttack),
    reinterpret_cast<void*>(&BossGoma_FloorDamaged),
};
static void* const kBossActions_ACTOR_BOSS_DODONGO[] = {
    reinterpret_cast<void*>(&BossDodongo_IntroCutscene),
    reinterpret_cast<void*>(&BossDodongo_Damaged),
    reinterpret_cast<void*>(&BossDodongo_Explode),
    reinterpret_cast<void*>(&BossDodongo_Walk),
    reinterpret_cast<void*>(&BossDodongo_Roll),
    reinterpret_cast<void*>(&BossDodongo_BlowFire),
    reinterpret_cast<void*>(&BossDodongo_Inhale),
    reinterpret_cast<void*>(&BossDodongo_LayDown),
    reinterpret_cast<void*>(&BossDodongo_Vulnerable),
    reinterpret_cast<void*>(&BossDodongo_GetUp),
    reinterpret_cast<void*>(&BossDodongo_DeathCutscene),
};
static void* const kBossActions_ACTOR_BOSS_VA[] = {
    reinterpret_cast<void*>(&BossVa_BodyIntro),
    reinterpret_cast<void*>(&BossVa_BodyPhase1),
    reinterpret_cast<void*>(&BossVa_BodyPhase2),
    reinterpret_cast<void*>(&BossVa_BodyPhase3),
    reinterpret_cast<void*>(&BossVa_BodyPhase4),
    reinterpret_cast<void*>(&BossVa_BodyDeath),
    reinterpret_cast<void*>(&BossVa_SupportIntro),
    reinterpret_cast<void*>(&BossVa_SupportAttached),
    reinterpret_cast<void*>(&BossVa_SupportCut),
    reinterpret_cast<void*>(&BossVa_Stump),
    reinterpret_cast<void*>(&BossVa_ZapperIntro),
    reinterpret_cast<void*>(&BossVa_ZapperAttack),
    reinterpret_cast<void*>(&BossVa_ZapperDamaged),
    reinterpret_cast<void*>(&BossVa_ZapperDeath),
    reinterpret_cast<void*>(&BossVa_ZapperEnraged),
    reinterpret_cast<void*>(&BossVa_ZapperHold),
    reinterpret_cast<void*>(&BossVa_BariIntro),
    reinterpret_cast<void*>(&BossVa_BariPhase3Attack),
    reinterpret_cast<void*>(&BossVa_BariPhase2Attack),
    reinterpret_cast<void*>(&BossVa_BariPhase3Stunned),
    reinterpret_cast<void*>(&BossVa_BariDeath),
    reinterpret_cast<void*>(&BossVa_Door),
};
static void* const kBossActions_ACTOR_BOSS_FD[] = {
    reinterpret_cast<void*>(&BossFd_Wait),
    reinterpret_cast<void*>(&BossFd_Fly),
};
static void* const kBossActions_ACTOR_BOSS_FD2[] = {
    reinterpret_cast<void*>(&BossFd2_Wait),
    reinterpret_cast<void*>(&BossFd2_Emerge),
    reinterpret_cast<void*>(&BossFd2_Idle),
    reinterpret_cast<void*>(&BossFd2_Burrow),
    reinterpret_cast<void*>(&BossFd2_BreatheFire),
    reinterpret_cast<void*>(&BossFd2_ClawSwipe),
    reinterpret_cast<void*>(&BossFd2_Vulnerable),
    reinterpret_cast<void*>(&BossFd2_Damaged),
    reinterpret_cast<void*>(&BossFd2_Death),
};
static void* const kBossActions_ACTOR_BOSS_MO[] = {
    reinterpret_cast<void*>(&BossMo_Tentacle),
};
static void* const kBossActions_ACTOR_BOSS_SST[] = {
    reinterpret_cast<void*>(&BossSst_HeadLurk),
    reinterpret_cast<void*>(&BossSst_HeadIntro),
    reinterpret_cast<void*>(&BossSst_HeadWait),
    reinterpret_cast<void*>(&BossSst_HeadNeutral),
    reinterpret_cast<void*>(&BossSst_HeadDamagedHand),
    reinterpret_cast<void*>(&BossSst_HeadReadyCharge),
    reinterpret_cast<void*>(&BossSst_HeadCharge),
    reinterpret_cast<void*>(&BossSst_HeadEndCharge),
    reinterpret_cast<void*>(&BossSst_HeadFrozenHand),
    reinterpret_cast<void*>(&BossSst_HeadUnfreezeHand),
    reinterpret_cast<void*>(&BossSst_HeadStunned),
    reinterpret_cast<void*>(&BossSst_HeadVulnerable),
    reinterpret_cast<void*>(&BossSst_HeadDamage),
    reinterpret_cast<void*>(&BossSst_HeadRecover),
    reinterpret_cast<void*>(&BossSst_HeadDeath),
    reinterpret_cast<void*>(&BossSst_HeadThrash),
    reinterpret_cast<void*>(&BossSst_HeadDarken),
    reinterpret_cast<void*>(&BossSst_HeadFall),
    reinterpret_cast<void*>(&BossSst_HeadMelt),
    reinterpret_cast<void*>(&BossSst_HeadFinish),
    reinterpret_cast<void*>(&BossSst_HandWait),
    reinterpret_cast<void*>(&BossSst_HandDownbeat),
    reinterpret_cast<void*>(&BossSst_HandDownbeatEnd),
    reinterpret_cast<void*>(&BossSst_HandOffbeat),
    reinterpret_cast<void*>(&BossSst_HandOffbeatEnd),
    reinterpret_cast<void*>(&BossSst_HandEndSlam),
    reinterpret_cast<void*>(&BossSst_HandRetreat),
    reinterpret_cast<void*>(&BossSst_HandReadySlam),
    reinterpret_cast<void*>(&BossSst_HandSlam),
    reinterpret_cast<void*>(&BossSst_HandReadySweep),
    reinterpret_cast<void*>(&BossSst_HandSweep),
    reinterpret_cast<void*>(&BossSst_HandReadyPunch),
    reinterpret_cast<void*>(&BossSst_HandPunch),
    reinterpret_cast<void*>(&BossSst_HandReadyClap),
    reinterpret_cast<void*>(&BossSst_HandClap),
    reinterpret_cast<void*>(&BossSst_HandEndClap),
    reinterpret_cast<void*>(&BossSst_HandReadyGrab),
    reinterpret_cast<void*>(&BossSst_HandGrab),
    reinterpret_cast<void*>(&BossSst_HandCrush),
    reinterpret_cast<void*>(&BossSst_HandEndCrush),
    reinterpret_cast<void*>(&BossSst_HandSwing),
    reinterpret_cast<void*>(&BossSst_HandReel),
    reinterpret_cast<void*>(&BossSst_HandReadyShake),
    reinterpret_cast<void*>(&BossSst_HandShake),
    reinterpret_cast<void*>(&BossSst_HandReadyCharge),
    reinterpret_cast<void*>(&BossSst_HandStunned),
    reinterpret_cast<void*>(&BossSst_HandDamage),
    reinterpret_cast<void*>(&BossSst_HandThrash),
    reinterpret_cast<void*>(&BossSst_HandDarken),
    reinterpret_cast<void*>(&BossSst_HandFall),
    reinterpret_cast<void*>(&BossSst_HandMelt),
    reinterpret_cast<void*>(&BossSst_HandFinish),
    reinterpret_cast<void*>(&BossSst_HandRecover),
    reinterpret_cast<void*>(&BossSst_HandFrozen),
    reinterpret_cast<void*>(&BossSst_HandReadyBreakIce),
    reinterpret_cast<void*>(&BossSst_HandBreakIce),
};
static void* const kBossActions_ACTOR_BOSS_TW[] = {
    reinterpret_cast<void*>(&BossTw_BlastFire),
    reinterpret_cast<void*>(&BossTw_BlastIce),
    reinterpret_cast<void*>(&BossTw_DeathBall),
    reinterpret_cast<void*>(&BossTw_TurnToPlayer),
    reinterpret_cast<void*>(&BossTw_FlyTo),
    reinterpret_cast<void*>(&BossTw_ShootBeam),
    reinterpret_cast<void*>(&BossTw_FinishBeamShoot),
    reinterpret_cast<void*>(&BossTw_HitByBeam),
    reinterpret_cast<void*>(&BossTw_Laugh),
    reinterpret_cast<void*>(&BossTw_Spin),
    reinterpret_cast<void*>(&BossTw_MergeCS),
    reinterpret_cast<void*>(&BossTw_Wait),
    reinterpret_cast<void*>(&BossTw_TwinrovaMergeCS),
    reinterpret_cast<void*>(&BossTw_DeathCS),
    reinterpret_cast<void*>(&BossTw_CSWait),
    reinterpret_cast<void*>(&BossTw_TwinrovaIntroCS),
    reinterpret_cast<void*>(&BossTw_TwinrovaDeathCS),
    reinterpret_cast<void*>(&BossTw_TwinrovaArriveAtTarget),
    reinterpret_cast<void*>(&BossTw_TwinrovaChargeBlast),
    reinterpret_cast<void*>(&BossTw_TwinrovaShootBlast),
    reinterpret_cast<void*>(&BossTw_TwinrovaDoneBlastShoot),
    reinterpret_cast<void*>(&BossTw_TwinrovaStun),
    reinterpret_cast<void*>(&BossTw_TwinrovaGetUp),
    reinterpret_cast<void*>(&BossTw_TwinrovaFly),
    reinterpret_cast<void*>(&BossTw_TwinrovaSpin),
    reinterpret_cast<void*>(&BossTw_TwinrovaLaugh),
};
static void* const kBossActions_ACTOR_BOSS_GANONDROF[] = {
    reinterpret_cast<void*>(&BossGanondrof_Intro),
    reinterpret_cast<void*>(&BossGanondrof_Paintings),
    reinterpret_cast<void*>(&BossGanondrof_Neutral),
    reinterpret_cast<void*>(&BossGanondrof_Throw),
    reinterpret_cast<void*>(&BossGanondrof_Return),
    reinterpret_cast<void*>(&BossGanondrof_Stunned),
    reinterpret_cast<void*>(&BossGanondrof_Block),
    reinterpret_cast<void*>(&BossGanondrof_Charge),
    reinterpret_cast<void*>(&BossGanondrof_Death),
};
static void* const kBossActions_ACTOR_BOSS_GANON[] = {
    reinterpret_cast<void*>(&BossGanon_IntroCutscene),
    reinterpret_cast<void*>(&BossGanon_SetupIntroCutscene),
    reinterpret_cast<void*>(&BossGanon_DeathAndTowerCutscene),
    reinterpret_cast<void*>(&BossGanon_SetupTowerCutscene),
    reinterpret_cast<void*>(&BossGanon_PoundFloor),
    reinterpret_cast<void*>(&BossGanon_ChargeBigMagic),
    reinterpret_cast<void*>(&BossGanon_Wait),
    reinterpret_cast<void*>(&BossGanon_ChargeLightBall),
    reinterpret_cast<void*>(&BossGanon_PlayTennis),
    reinterpret_cast<void*>(&BossGanon_Block),
    reinterpret_cast<void*>(&BossGanon_HitByLightBall),
    reinterpret_cast<void*>(&BossGanon_Vulnerable),
    reinterpret_cast<void*>(&BossGanon_Damaged),
};
static void* const kBossActions_ACTOR_BOSS_GANON2[] = {
    reinterpret_cast<void*>(&func_808FD5F4),
    reinterpret_cast<void*>(&func_808FFEBC),
    reinterpret_cast<void*>(&func_808FFDB0),
    reinterpret_cast<void*>(&func_808FFFE0),
    reinterpret_cast<void*>(&func_80900104),
    reinterpret_cast<void*>(&func_8090026C),
    reinterpret_cast<void*>(&func_80900344),
    reinterpret_cast<void*>(&func_80900650),
    reinterpret_cast<void*>(&func_80900890),
    reinterpret_cast<void*>(&func_8090120C),
};

static const BossActionList kBossActionLists[] = {
    { ACTOR_BOSS_GOMA, kBossActions_ACTOR_BOSS_GOMA, 18 },
    { ACTOR_BOSS_DODONGO, kBossActions_ACTOR_BOSS_DODONGO, 11 },
    { ACTOR_BOSS_VA, kBossActions_ACTOR_BOSS_VA, 22 },
    { ACTOR_BOSS_FD, kBossActions_ACTOR_BOSS_FD, 2 },
    { ACTOR_BOSS_FD2, kBossActions_ACTOR_BOSS_FD2, 9 },
    { ACTOR_BOSS_MO, kBossActions_ACTOR_BOSS_MO, 1 },
    { ACTOR_BOSS_SST, kBossActions_ACTOR_BOSS_SST, 56 },
    { ACTOR_BOSS_TW, kBossActions_ACTOR_BOSS_TW, 26 },
    { ACTOR_BOSS_GANONDROF, kBossActions_ACTOR_BOSS_GANONDROF, 9 },
    { ACTOR_BOSS_GANON, kBossActions_ACTOR_BOSS_GANON, 13 },
    { ACTOR_BOSS_GANON2, kBossActions_ACTOR_BOSS_GANON2, 10 },
};

static const char* const kBossActionNames[] = {
    "BossGoma_Defeated",
    "BossGoma_Encounter",
    "BossGoma_FloorIdle",
    "BossGoma_CeilingIdle",
    "BossGoma_FallJump",
    "BossGoma_FallStruckDown",
    "BossGoma_CeilingSpawnGohmas",
    "BossGoma_CeilingPrepareSpawnGohmas",
    "BossGoma_WallClimb",
    "BossGoma_CeilingMoveToCenter",
    "BossGoma_FloorMain",
    "BossGoma_FloorLand",
    "BossGoma_FloorLandStruckDown",
    "BossGoma_FloorStunned",
    "BossGoma_FloorAttackPosture",
    "BossGoma_FloorPrepareAttack",
    "BossGoma_FloorAttack",
    "BossGoma_FloorDamaged",
    "BossDodongo_IntroCutscene",
    "BossDodongo_Damaged",
    "BossDodongo_Explode",
    "BossDodongo_Walk",
    "BossDodongo_Roll",
    "BossDodongo_BlowFire",
    "BossDodongo_Inhale",
    "BossDodongo_LayDown",
    "BossDodongo_Vulnerable",
    "BossDodongo_GetUp",
    "BossDodongo_DeathCutscene",
    "BossVa_BodyIntro",
    "BossVa_BodyPhase1",
    "BossVa_BodyPhase2",
    "BossVa_BodyPhase3",
    "BossVa_BodyPhase4",
    "BossVa_BodyDeath",
    "BossVa_SupportIntro",
    "BossVa_SupportAttached",
    "BossVa_SupportCut",
    "BossVa_Stump",
    "BossVa_ZapperIntro",
    "BossVa_ZapperAttack",
    "BossVa_ZapperDamaged",
    "BossVa_ZapperDeath",
    "BossVa_ZapperEnraged",
    "BossVa_ZapperHold",
    "BossVa_BariIntro",
    "BossVa_BariPhase3Attack",
    "BossVa_BariPhase2Attack",
    "BossVa_BariPhase3Stunned",
    "BossVa_BariDeath",
    "BossVa_Door",
    "BossFd_Wait",
    "BossFd_Fly",
    "BossFd2_Wait",
    "BossFd2_Emerge",
    "BossFd2_Idle",
    "BossFd2_Burrow",
    "BossFd2_BreatheFire",
    "BossFd2_ClawSwipe",
    "BossFd2_Vulnerable",
    "BossFd2_Damaged",
    "BossFd2_Death",
    "BossMo_Tentacle",
    "BossSst_HeadLurk",
    "BossSst_HeadIntro",
    "BossSst_HeadWait",
    "BossSst_HeadNeutral",
    "BossSst_HeadDamagedHand",
    "BossSst_HeadReadyCharge",
    "BossSst_HeadCharge",
    "BossSst_HeadEndCharge",
    "BossSst_HeadFrozenHand",
    "BossSst_HeadUnfreezeHand",
    "BossSst_HeadStunned",
    "BossSst_HeadVulnerable",
    "BossSst_HeadDamage",
    "BossSst_HeadRecover",
    "BossSst_HeadDeath",
    "BossSst_HeadThrash",
    "BossSst_HeadDarken",
    "BossSst_HeadFall",
    "BossSst_HeadMelt",
    "BossSst_HeadFinish",
    "BossSst_HandWait",
    "BossSst_HandDownbeat",
    "BossSst_HandDownbeatEnd",
    "BossSst_HandOffbeat",
    "BossSst_HandOffbeatEnd",
    "BossSst_HandEndSlam",
    "BossSst_HandRetreat",
    "BossSst_HandReadySlam",
    "BossSst_HandSlam",
    "BossSst_HandReadySweep",
    "BossSst_HandSweep",
    "BossSst_HandReadyPunch",
    "BossSst_HandPunch",
    "BossSst_HandReadyClap",
    "BossSst_HandClap",
    "BossSst_HandEndClap",
    "BossSst_HandReadyGrab",
    "BossSst_HandGrab",
    "BossSst_HandCrush",
    "BossSst_HandEndCrush",
    "BossSst_HandSwing",
    "BossSst_HandReel",
    "BossSst_HandReadyShake",
    "BossSst_HandShake",
    "BossSst_HandReadyCharge",
    "BossSst_HandStunned",
    "BossSst_HandDamage",
    "BossSst_HandThrash",
    "BossSst_HandDarken",
    "BossSst_HandFall",
    "BossSst_HandMelt",
    "BossSst_HandFinish",
    "BossSst_HandRecover",
    "BossSst_HandFrozen",
    "BossSst_HandReadyBreakIce",
    "BossSst_HandBreakIce",
    "BossTw_BlastFire",
    "BossTw_BlastIce",
    "BossTw_DeathBall",
    "BossTw_TurnToPlayer",
    "BossTw_FlyTo",
    "BossTw_ShootBeam",
    "BossTw_FinishBeamShoot",
    "BossTw_HitByBeam",
    "BossTw_Laugh",
    "BossTw_Spin",
    "BossTw_MergeCS",
    "BossTw_Wait",
    "BossTw_TwinrovaMergeCS",
    "BossTw_DeathCS",
    "BossTw_CSWait",
    "BossTw_TwinrovaIntroCS",
    "BossTw_TwinrovaDeathCS",
    "BossTw_TwinrovaArriveAtTarget",
    "BossTw_TwinrovaChargeBlast",
    "BossTw_TwinrovaShootBlast",
    "BossTw_TwinrovaDoneBlastShoot",
    "BossTw_TwinrovaStun",
    "BossTw_TwinrovaGetUp",
    "BossTw_TwinrovaFly",
    "BossTw_TwinrovaSpin",
    "BossTw_TwinrovaLaugh",
    "BossGanondrof_Intro",
    "BossGanondrof_Paintings",
    "BossGanondrof_Neutral",
    "BossGanondrof_Throw",
    "BossGanondrof_Return",
    "BossGanondrof_Stunned",
    "BossGanondrof_Block",
    "BossGanondrof_Charge",
    "BossGanondrof_Death",
    "BossGanon_IntroCutscene",
    "BossGanon_SetupIntroCutscene",
    "BossGanon_DeathAndTowerCutscene",
    "BossGanon_SetupTowerCutscene",
    "BossGanon_PoundFloor",
    "BossGanon_ChargeBigMagic",
    "BossGanon_Wait",
    "BossGanon_ChargeLightBall",
    "BossGanon_PlayTennis",
    "BossGanon_Block",
    "BossGanon_HitByLightBall",
    "BossGanon_Vulnerable",
    "BossGanon_Damaged",
    "func_808FD5F4",
    "func_808FFEBC",
    "func_808FFDB0",
    "func_808FFFE0",
    "func_80900104",
    "func_8090026C",
    "func_80900344",
    "func_80900650",
    "func_80900890",
    "func_8090120C",
};

static void* BossActionPtr(const Actor* actor) {
    switch (actor->id) {
        case ACTOR_BOSS_GOMA:
            return reinterpret_cast<void*>(reinterpret_cast<const BossGoma*>(actor)->actionFunc);
        case ACTOR_BOSS_DODONGO:
            return reinterpret_cast<void*>(reinterpret_cast<const BossDodongo*>(actor)->actionFunc);
        case ACTOR_BOSS_VA:
            return reinterpret_cast<void*>(reinterpret_cast<const BossVa*>(actor)->actionFunc);
        case ACTOR_BOSS_FD:
            return reinterpret_cast<void*>(reinterpret_cast<const BossFd*>(actor)->actionFunc);
        case ACTOR_BOSS_FD2:
            return reinterpret_cast<void*>(reinterpret_cast<const BossFd2*>(actor)->actionFunc);
        case ACTOR_BOSS_MO:
            return reinterpret_cast<void*>(reinterpret_cast<const BossMo*>(actor)->actionFunc);
        case ACTOR_BOSS_SST:
            return reinterpret_cast<void*>(reinterpret_cast<const BossSst*>(actor)->actionFunc);
        case ACTOR_BOSS_TW:
            return reinterpret_cast<void*>(reinterpret_cast<const BossTw*>(actor)->actionFunc);
        case ACTOR_BOSS_GANONDROF:
            return reinterpret_cast<void*>(reinterpret_cast<const BossGanondrof*>(actor)->actionFunc);
        case ACTOR_BOSS_GANON:
            return reinterpret_cast<void*>(reinterpret_cast<const BossGanon*>(actor)->actionFunc);
        case ACTOR_BOSS_GANON2:
            return reinterpret_cast<void*>(reinterpret_cast<const BossGanon2*>(actor)->actionFunc);
        default:
            return nullptr;
    }
}

// Number of the phase (position of the current actionFunc in the boss's list); -1 = not a listed boss / action
static int BossActionIndex(const Actor* actor) {
    void* current = BossActionPtr(actor);
    for (const BossActionList& list : kBossActionLists) {
        if (list.actorId == actor->id) {
            for (int i = 0; i < list.count; i++) {
                if (list.actions[i] == current) {
                    return i;
                }
            }
        }
    }
    return -1;
}

static const char* BossActionName(int actorId, int index) {
    int offset = 0;
    for (const BossActionList& list : kBossActionLists) {
        if (list.actorId == actorId) {
            return (index >= 0 && index < list.count) ? kBossActionNames[offset + index] : "?";
        }
        offset += list.count;
    }
    return "?";
}
