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
void BossGoma_SetupFloorIdle(BossGoma* self);
void BossGoma_SetupCeilingIdle(BossGoma* self);
void BossGoma_SetupFallJump(BossGoma* self);
void BossGoma_SetupFallStruckDown(BossGoma* self);
void BossGoma_SetupCeilingSpawnGohmas(BossGoma* self);
void BossGoma_SetupCeilingPrepareSpawnGohmas(BossGoma* self);
void BossGoma_SetupWallClimb(BossGoma* self);
void BossGoma_SetupCeilingMoveToCenter(BossGoma* self);
void BossGoma_SetupFloorMain(BossGoma* self);
void BossGoma_SetupFloorLand(BossGoma* self);
void BossGoma_SetupFloorLandStruckDown(BossGoma* self);
void BossGoma_SetupFloorStunned(BossGoma* self);
void BossGoma_SetupFloorAttackPosture(BossGoma* self);
void BossGoma_SetupFloorPrepareAttack(BossGoma* self);
void BossGoma_SetupFloorAttack(BossGoma* self);
void BossGoma_SetupFloorDamaged(BossGoma* self);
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
void BossDodongo_SetupDamaged(BossDodongo* self);
void BossDodongo_SetupExplode(BossDodongo* self);
void BossDodongo_SetupRoll(BossDodongo* self);
void BossDodongo_SetupBlowFire(BossDodongo* self);
void BossDodongo_SetupInhale(BossDodongo* self);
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
void BossVa_SetupBodyPhase1(BossVa* self);
void BossVa_SetupBodyPhase2(BossVa* self, PlayState* play);
void BossVa_SetupBodyPhase3(BossVa* self);
void BossVa_SetupBodyPhase4(BossVa* self, PlayState* play);
void BossVa_SetupSupportAttached(BossVa* self, PlayState* play);
void BossVa_SetupSupportCut(BossVa* self, PlayState* play);
void BossVa_SetupStump(BossVa* self, PlayState* play);
void BossVa_SetupZapperAttack(BossVa* self, PlayState* play);
void BossVa_SetupZapperDamaged(BossVa* self, PlayState* play);
void BossVa_SetupZapperEnraged(BossVa* self, PlayState* play);
void BossVa_SetupZapperHold(BossVa* self, PlayState* play);
void BossVa_SetupBariPhase2Attack(BossVa* self, PlayState* play);
void BossVa_SetupBariPhase3Stunned(BossVa* self, PlayState* play);
void BossVa_SetupDoor(BossVa* self, PlayState* play);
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
void BossFd2_SetupEmerge(BossFd2* self, PlayState* play);
void BossFd2_SetupIdle(BossFd2* self, PlayState* play);
void BossFd2_SetupBurrow(BossFd2* self, PlayState* play);
void BossFd2_SetupBreatheFire(BossFd2* self, PlayState* play);
void BossFd2_SetupClawSwipe(BossFd2* self, PlayState* play);
void BossFd2_SetupVulnerable(BossFd2* self, PlayState* play);
void BossFd2_SetupDamaged(BossFd2* self, PlayState* play);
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
void BossSst_HeadSetupLurk(BossSst* self);
void BossSst_HeadSetupWait(BossSst* self);
void BossSst_HeadSetupNeutral(BossSst* self);
void BossSst_HeadSetupReadyCharge(BossSst* self);
void BossSst_HeadSetupCharge(BossSst* self);
void BossSst_HeadSetupEndCharge(BossSst* self);
void BossSst_HeadSetupFrozenHand(BossSst* self);
void BossSst_HeadSetupUnfreezeHand(BossSst* self);
void BossSst_HeadSetupStunned(BossSst* self);
void BossSst_HeadSetupVulnerable(BossSst* self);
void BossSst_HeadSetupDamage(BossSst* self);
void BossSst_HeadSetupRecover(BossSst* self);
void BossSst_HeadSetupThrash(BossSst* self);
void BossSst_HeadSetupDarken(BossSst* self);
void BossSst_HeadSetupFall(BossSst* self);
void BossSst_HeadSetupMelt(BossSst* self);
void BossSst_HandSetupWait(BossSst* self);
void BossSst_HandSetupDownbeat(BossSst* self);
void BossSst_HandSetupDownbeatEnd(BossSst* self);
void BossSst_HandSetupOffbeat(BossSst* self);
void BossSst_HandSetupOffbeatEnd(BossSst* self);
void BossSst_HandSetupEndSlam(BossSst* self);
void BossSst_HandSetupRetreat(BossSst* self);
void BossSst_HandSetupReadySlam(BossSst* self);
void BossSst_HandSetupSlam(BossSst* self);
void BossSst_HandSetupReadySweep(BossSst* self);
void BossSst_HandSetupSweep(BossSst* self);
void BossSst_HandSetupReadyPunch(BossSst* self);
void BossSst_HandSetupPunch(BossSst* self);
void BossSst_HandSetupReadyClap(BossSst* self);
void BossSst_HandSetupClap(BossSst* self);
void BossSst_HandSetupEndClap(BossSst* self);
void BossSst_HandSetupReadyGrab(BossSst* self);
void BossSst_HandSetupGrab(BossSst* self);
void BossSst_HandSetupCrush(BossSst* self);
void BossSst_HandSetupEndCrush(BossSst* self);
void BossSst_HandSetupSwing(BossSst* self);
void BossSst_HandSetupReel(BossSst* self);
void BossSst_HandSetupReadyShake(BossSst* self);
void BossSst_HandSetupShake(BossSst* self);
void BossSst_HandSetupReadyCharge(BossSst* self);
void BossSst_HandSetupStunned(BossSst* self);
void BossSst_HandSetupDamage(BossSst* self);
void BossSst_HandSetupThrash(BossSst* self);
void BossSst_HandSetupDarken(BossSst* self);
void BossSst_HandSetupFall(BossSst* self);
void BossSst_HandSetupMelt(BossSst* self);
void BossSst_HandSetupRecover(BossSst* self);
void BossSst_HandSetupFrozen(BossSst* self);
void BossSst_HandSetupReadyBreakIce(BossSst* self);
void BossSst_HandSetupBreakIce(BossSst* self);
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
void BossTw_SetupTurnToPlayer(BossTw* self, PlayState* play);
void BossTw_SetupHitByBeam(BossTw* self, PlayState* play);
void BossTw_SetupLaugh(BossTw* self, PlayState* play);
void BossTw_SetupSpin(BossTw* self, PlayState* play);
void BossTw_SetupWait(BossTw* self, PlayState* play);
void BossTw_SetupCSWait(BossTw* self, PlayState* play);
void BossTw_TwinrovaSetupArriveAtTarget(BossTw* self, PlayState* play);
void BossTw_TwinrovaSetupChargeBlast(BossTw* self, PlayState* play);
void BossTw_TwinrovaSetupShootBlast(BossTw* self, PlayState* play);
void BossTw_TwinrovaSetupDoneBlastShoot(BossTw* self, PlayState* play);
void BossTw_TwinrovaSetupGetUp(BossTw* self, PlayState* play);
void BossTw_TwinrovaSetupFly(BossTw* self, PlayState* play);
void BossTw_TwinrovaSetupSpin(BossTw* self, PlayState* play);
void BossTw_TwinrovaSetupLaugh(BossTw* self, PlayState* play);
void BossGanondrof_Intro(BossGanondrof* self, PlayState* play);
void BossGanondrof_Paintings(BossGanondrof* self, PlayState* play);
void BossGanondrof_Neutral(BossGanondrof* self, PlayState* play);
void BossGanondrof_Throw(BossGanondrof* self, PlayState* play);
void BossGanondrof_Return(BossGanondrof* self, PlayState* play);
void BossGanondrof_Stunned(BossGanondrof* self, PlayState* play);
void BossGanondrof_Block(BossGanondrof* self, PlayState* play);
void BossGanondrof_Charge(BossGanondrof* self, PlayState* play);
void BossGanondrof_Death(BossGanondrof* self, PlayState* play);
void BossGanondrof_SetupPaintings(BossGanondrof* self);
void BossGanondrof_SetupThrow(BossGanondrof* self, PlayState* play);
void BossGanondrof_SetupReturn(BossGanondrof* self, PlayState* play);
void BossGanondrof_SetupStunned(BossGanondrof* self, PlayState* play);
void BossGanondrof_SetupBlock(BossGanondrof* self, PlayState* play);
void BossGanondrof_SetupCharge(BossGanondrof* self, PlayState* play);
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
void BossGanon_SetupPoundFloor(BossGanon* self, PlayState* play);
void BossGanon_SetupChargeBigMagic(BossGanon* self, PlayState* play);
void BossGanon_SetupWait(BossGanon* self, PlayState* play);
void BossGanon_SetupChargeLightBall(BossGanon* self, PlayState* play);
void BossGanon_SetupPlayTennis(BossGanon* self, PlayState* play);
void BossGanon_SetupBlock(BossGanon* self, PlayState* play);
void BossGanon_SetupHitByLightBall(BossGanon* self, PlayState* play);
void BossGanon_SetupDamaged(BossGanon* self, PlayState* play);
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
void func_808FFF90(BossGanon2* self, PlayState* play);
void func_809000A0(BossGanon2* self, PlayState* play);
void func_80900210(BossGanon2* self, PlayState* play);
void func_809002CC(BossGanon2* self, PlayState* play);
void func_80900580(BossGanon2* self, PlayState* play);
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

// Is this phase a cutscene / intro / death that every device runs by itself (never forced, never forced out of)?
static bool BossPhaseIsLocalOnly(int actorId, int index) {
    switch (actorId) {
        case ACTOR_BOSS_GOMA:
            switch (index) {
                case 0:
                case 1:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_DODONGO:
            switch (index) {
                case 0:
                case 3:
                case 10:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_VA:
            switch (index) {
                case 0:
                case 5:
                case 6:
                case 10:
                case 13:
                case 16:
                case 20:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_FD:
            switch (index) {
                case 1:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_FD2:
            switch (index) {
                case 8:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_MO:
            switch (index) {
                case 0:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_SST:
            switch (index) {
                case 1:
                case 14:
                case 19:
                case 51:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_TW:
            switch (index) {
                case 0:
                case 1:
                case 2:
                case 5:
                case 6:
                case 10:
                case 12:
                case 13:
                case 15:
                case 16:
                case 21:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_GANONDROF:
            switch (index) {
                case 0:
                case 8:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_GANON:
            switch (index) {
                case 0:
                case 1:
                case 2:
                case 3:
                    return true;
                default:
                    return false;
            }
        case ACTOR_BOSS_GANON2:
            switch (index) {
                case 0:
                case 8:
                case 9:
                    return true;
                default:
                    return false;
            }
        default:
            return false;
    }
}

// Puts a copy of the boss into phase `index` with the game's own setup function of that phase (the one function that
// assigns it). Returns false when the phase has no such setup (several, private, cutscene) and nothing was done.
static bool BossForcePhaseGeneric(Actor* actor, PlayState* play, int index) {
    (void)play;
    switch (actor->id) {
        case ACTOR_BOSS_GOMA: {
            BossGoma* self = reinterpret_cast<BossGoma*>(actor);
            switch (index) {
                case 2:
                    BossGoma_SetupFloorIdle(self);
                    return true;
                case 3:
                    BossGoma_SetupCeilingIdle(self);
                    return true;
                case 4:
                    BossGoma_SetupFallJump(self);
                    return true;
                case 5:
                    BossGoma_SetupFallStruckDown(self);
                    return true;
                case 6:
                    BossGoma_SetupCeilingSpawnGohmas(self);
                    return true;
                case 7:
                    BossGoma_SetupCeilingPrepareSpawnGohmas(self);
                    return true;
                case 8:
                    BossGoma_SetupWallClimb(self);
                    return true;
                case 9:
                    BossGoma_SetupCeilingMoveToCenter(self);
                    return true;
                case 10:
                    BossGoma_SetupFloorMain(self);
                    return true;
                case 11:
                    BossGoma_SetupFloorLand(self);
                    return true;
                case 12:
                    BossGoma_SetupFloorLandStruckDown(self);
                    return true;
                case 13:
                    BossGoma_SetupFloorStunned(self);
                    return true;
                case 14:
                    BossGoma_SetupFloorAttackPosture(self);
                    return true;
                case 15:
                    BossGoma_SetupFloorPrepareAttack(self);
                    return true;
                case 16:
                    BossGoma_SetupFloorAttack(self);
                    return true;
                case 17:
                    BossGoma_SetupFloorDamaged(self);
                    return true;
                default:
                    return false;
            }
        }
        case ACTOR_BOSS_DODONGO: {
            BossDodongo* self = reinterpret_cast<BossDodongo*>(actor);
            switch (index) {
                case 1:
                    BossDodongo_SetupDamaged(self);
                    return true;
                case 2:
                    BossDodongo_SetupExplode(self);
                    return true;
                case 4:
                    BossDodongo_SetupRoll(self);
                    return true;
                case 5:
                    BossDodongo_SetupBlowFire(self);
                    return true;
                case 6:
                    BossDodongo_SetupInhale(self);
                    return true;
                case 7:
                    BossDodongo_Explode(self, play);
                    return true;
                case 8:
                    BossDodongo_LayDown(self, play);
                    return true;
                case 9:
                    BossDodongo_Vulnerable(self, play);
                    return true;
                default:
                    return false;
            }
        }
        case ACTOR_BOSS_VA: {
            BossVa* self = reinterpret_cast<BossVa*>(actor);
            switch (index) {
                case 1:
                    BossVa_SetupBodyPhase1(self);
                    return true;
                case 2:
                    BossVa_SetupBodyPhase2(self, play);
                    return true;
                case 3:
                    BossVa_SetupBodyPhase3(self);
                    return true;
                case 4:
                    BossVa_SetupBodyPhase4(self, play);
                    return true;
                case 7:
                    BossVa_SetupSupportAttached(self, play);
                    return true;
                case 8:
                    BossVa_SetupSupportCut(self, play);
                    return true;
                case 9:
                    BossVa_SetupStump(self, play);
                    return true;
                case 11:
                    BossVa_SetupZapperAttack(self, play);
                    return true;
                case 12:
                    BossVa_SetupZapperDamaged(self, play);
                    return true;
                case 14:
                    BossVa_SetupZapperEnraged(self, play);
                    return true;
                case 15:
                    BossVa_SetupZapperHold(self, play);
                    return true;
                case 18:
                    BossVa_SetupBariPhase2Attack(self, play);
                    return true;
                case 19:
                    BossVa_SetupBariPhase3Stunned(self, play);
                    return true;
                case 21:
                    BossVa_SetupDoor(self, play);
                    return true;
                default:
                    return false;
            }
        }
        case ACTOR_BOSS_FD2: {
            BossFd2* self = reinterpret_cast<BossFd2*>(actor);
            switch (index) {
                case 1:
                    BossFd2_SetupEmerge(self, play);
                    return true;
                case 2:
                    BossFd2_SetupIdle(self, play);
                    return true;
                case 3:
                    BossFd2_SetupBurrow(self, play);
                    return true;
                case 4:
                    BossFd2_SetupBreatheFire(self, play);
                    return true;
                case 5:
                    BossFd2_SetupClawSwipe(self, play);
                    return true;
                case 6:
                    BossFd2_SetupVulnerable(self, play);
                    return true;
                case 7:
                    BossFd2_SetupDamaged(self, play);
                    return true;
                default:
                    return false;
            }
        }
        case ACTOR_BOSS_SST: {
            BossSst* self = reinterpret_cast<BossSst*>(actor);
            switch (index) {
                case 0:
                    BossSst_HeadSetupLurk(self);
                    return true;
                case 2:
                    BossSst_HeadSetupWait(self);
                    return true;
                case 3:
                    BossSst_HeadSetupNeutral(self);
                    return true;
                case 5:
                    BossSst_HeadSetupReadyCharge(self);
                    return true;
                case 6:
                    BossSst_HeadSetupCharge(self);
                    return true;
                case 7:
                    BossSst_HeadSetupEndCharge(self);
                    return true;
                case 8:
                    BossSst_HeadSetupFrozenHand(self);
                    return true;
                case 9:
                    BossSst_HeadSetupUnfreezeHand(self);
                    return true;
                case 10:
                    BossSst_HeadSetupStunned(self);
                    return true;
                case 11:
                    BossSst_HeadSetupVulnerable(self);
                    return true;
                case 12:
                    BossSst_HeadSetupDamage(self);
                    return true;
                case 13:
                    BossSst_HeadSetupRecover(self);
                    return true;
                case 15:
                    BossSst_HeadSetupThrash(self);
                    return true;
                case 16:
                    BossSst_HeadSetupDarken(self);
                    return true;
                case 17:
                    BossSst_HeadSetupFall(self);
                    return true;
                case 18:
                    BossSst_HeadSetupMelt(self);
                    return true;
                case 20:
                    BossSst_HandSetupWait(self);
                    return true;
                case 21:
                    BossSst_HandSetupDownbeat(self);
                    return true;
                case 22:
                    BossSst_HandSetupDownbeatEnd(self);
                    return true;
                case 23:
                    BossSst_HandSetupOffbeat(self);
                    return true;
                case 24:
                    BossSst_HandSetupOffbeatEnd(self);
                    return true;
                case 25:
                    BossSst_HandSetupEndSlam(self);
                    return true;
                case 26:
                    BossSst_HandSetupRetreat(self);
                    return true;
                case 27:
                    BossSst_HandSetupReadySlam(self);
                    return true;
                case 28:
                    BossSst_HandSetupSlam(self);
                    return true;
                case 29:
                    BossSst_HandSetupReadySweep(self);
                    return true;
                case 30:
                    BossSst_HandSetupSweep(self);
                    return true;
                case 31:
                    BossSst_HandSetupReadyPunch(self);
                    return true;
                case 32:
                    BossSst_HandSetupPunch(self);
                    return true;
                case 33:
                    BossSst_HandSetupReadyClap(self);
                    return true;
                case 34:
                    BossSst_HandSetupClap(self);
                    return true;
                case 35:
                    BossSst_HandSetupEndClap(self);
                    return true;
                case 36:
                    BossSst_HandSetupReadyGrab(self);
                    return true;
                case 37:
                    BossSst_HandSetupGrab(self);
                    return true;
                case 38:
                    BossSst_HandSetupCrush(self);
                    return true;
                case 39:
                    BossSst_HandSetupEndCrush(self);
                    return true;
                case 40:
                    BossSst_HandSetupSwing(self);
                    return true;
                case 41:
                    BossSst_HandSetupReel(self);
                    return true;
                case 42:
                    BossSst_HandSetupReadyShake(self);
                    return true;
                case 43:
                    BossSst_HandSetupShake(self);
                    return true;
                case 44:
                    BossSst_HandSetupReadyCharge(self);
                    return true;
                case 45:
                    BossSst_HandSetupStunned(self);
                    return true;
                case 46:
                    BossSst_HandSetupDamage(self);
                    return true;
                case 47:
                    BossSst_HandSetupThrash(self);
                    return true;
                case 48:
                    BossSst_HandSetupDarken(self);
                    return true;
                case 49:
                    BossSst_HandSetupFall(self);
                    return true;
                case 50:
                    BossSst_HandSetupMelt(self);
                    return true;
                case 52:
                    BossSst_HandSetupRecover(self);
                    return true;
                case 53:
                    BossSst_HandSetupFrozen(self);
                    return true;
                case 54:
                    BossSst_HandSetupReadyBreakIce(self);
                    return true;
                case 55:
                    BossSst_HandSetupBreakIce(self);
                    return true;
                default:
                    return false;
            }
        }
        case ACTOR_BOSS_TW: {
            BossTw* self = reinterpret_cast<BossTw*>(actor);
            switch (index) {
                case 3:
                    BossTw_SetupTurnToPlayer(self, play);
                    return true;
                case 7:
                    BossTw_SetupHitByBeam(self, play);
                    return true;
                case 8:
                    BossTw_SetupLaugh(self, play);
                    return true;
                case 9:
                    BossTw_SetupSpin(self, play);
                    return true;
                case 11:
                    BossTw_SetupWait(self, play);
                    return true;
                case 14:
                    BossTw_SetupCSWait(self, play);
                    return true;
                case 17:
                    BossTw_TwinrovaSetupArriveAtTarget(self, play);
                    return true;
                case 18:
                    BossTw_TwinrovaSetupChargeBlast(self, play);
                    return true;
                case 19:
                    BossTw_TwinrovaSetupShootBlast(self, play);
                    return true;
                case 20:
                    BossTw_TwinrovaSetupDoneBlastShoot(self, play);
                    return true;
                case 22:
                    BossTw_TwinrovaSetupGetUp(self, play);
                    return true;
                case 23:
                    BossTw_TwinrovaSetupFly(self, play);
                    return true;
                case 24:
                    BossTw_TwinrovaSetupSpin(self, play);
                    return true;
                case 25:
                    BossTw_TwinrovaSetupLaugh(self, play);
                    return true;
                default:
                    return false;
            }
        }
        case ACTOR_BOSS_GANONDROF: {
            BossGanondrof* self = reinterpret_cast<BossGanondrof*>(actor);
            switch (index) {
                case 1:
                    BossGanondrof_SetupPaintings(self);
                    return true;
                case 3:
                    BossGanondrof_SetupThrow(self, play);
                    return true;
                case 4:
                    BossGanondrof_SetupReturn(self, play);
                    return true;
                case 5:
                    BossGanondrof_SetupStunned(self, play);
                    return true;
                case 6:
                    BossGanondrof_SetupBlock(self, play);
                    return true;
                case 7:
                    BossGanondrof_SetupCharge(self, play);
                    return true;
                default:
                    return false;
            }
        }
        case ACTOR_BOSS_GANON: {
            BossGanon* self = reinterpret_cast<BossGanon*>(actor);
            switch (index) {
                case 4:
                    BossGanon_SetupPoundFloor(self, play);
                    return true;
                case 5:
                    BossGanon_SetupChargeBigMagic(self, play);
                    return true;
                case 6:
                    BossGanon_SetupWait(self, play);
                    return true;
                case 7:
                    BossGanon_SetupChargeLightBall(self, play);
                    return true;
                case 8:
                    BossGanon_SetupPlayTennis(self, play);
                    return true;
                case 9:
                    BossGanon_SetupBlock(self, play);
                    return true;
                case 10:
                    BossGanon_SetupHitByLightBall(self, play);
                    return true;
                case 12:
                    BossGanon_SetupDamaged(self, play);
                    return true;
                default:
                    return false;
            }
        }
        case ACTOR_BOSS_GANON2: {
            BossGanon2* self = reinterpret_cast<BossGanon2*>(actor);
            switch (index) {
                case 3:
                    func_808FFF90(self, play);
                    return true;
                case 4:
                    func_809000A0(self, play);
                    return true;
                case 5:
                    func_80900210(self, play);
                    return true;
                case 6:
                    func_809002CC(self, play);
                    return true;
                case 7:
                    func_80900580(self, play);
                    return true;
                default:
                    return false;
            }
        }
        default:
            return false;
    }
}
