## [7.23.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.22.0...v7.23.0) (2026-12-30)

### Features

* clear skin tint flags without a color ([#148](https://github.com/alandtse/EngineFixesSkyrim64/issues/148)) ([6890fa3](https://github.com/alandtse/EngineFixesSkyrim64/commit/6890fa3778543f3f05bdcaae8c88f04097ae00c1))
* fix far NPC path crash on fast travel ([#152](https://github.com/alandtse/EngineFixesSkyrim64/issues/152)) ([aa174f5](https://github.com/alandtse/EngineFixesSkyrim64/commit/aa174f565092d78b945f55ca0ecaae3c52c36d8d))
* free render targets left over on resize ([#149](https://github.com/alandtse/EngineFixesSkyrim64/issues/149)) ([4e57ed9](https://github.com/alandtse/EngineFixesSkyrim64/commit/4e57ed9820886d39a24edecd94184b659dc4b47d))
* guard stale refs in navmesh queues ([#151](https://github.com/alandtse/EngineFixesSkyrim64/issues/151)) ([e11e0ca](https://github.com/alandtse/EngineFixesSkyrim64/commit/e11e0ca06da38b4f4a0eb7e20570290e98fc6b7d))
* reset base height of reused land data ([#150](https://github.com/alandtse/EngineFixesSkyrim64/issues/150)) ([b6725df](https://github.com/alandtse/EngineFixesSkyrim64/commit/b6725df69649994170482cd8db82d102ec66fa04))
* **ui:** guard Scaleform display objects ([#146](https://github.com/alandtse/EngineFixesSkyrim64/issues/146)) ([76471af](https://github.com/alandtse/EngineFixesSkyrim64/commit/76471af25321daa1eaa28a63d15bb8ac2904f4b6))

### Bug Fixes

* lock FormCaching miss insert against delete ([#147](https://github.com/alandtse/EngineFixesSkyrim64/issues/147)) ([4e9f679](https://github.com/alandtse/EngineFixesSkyrim64/commit/4e9f6796b81ae2d13bfc6981132c5697bedeab8c))


### New Settings

* `[Fixes] bLandBaseHeight` (default `true`) — fixes land without height data taking the height of a cell unloaded before, which leaves loose pieces of ground above or below the sea
* `[Fixes] bPathFollowerRaceCrash` (default `true`) — fixes a crash, often on fast travel, when an NPC far away loses its path while it is still walking along it
* `[Fixes] bScaleformDisplayObjectNullGuard` (default `true`) — prevents a crash when Scaleform cannot resolve a display object such as a local map marker label
* `[Fixes] bSkinTintFlagWithoutColor` (default `true`) — fixes a crash from the skin color overwriting memory when a worn mesh has the FaceGen RGB tint flag on a material without a tint color
* `[Fixes] bRenderTargetResizeLeak` (default `true`) — fixes video memory leaking each time the game window is minimized, restored or resized
* `[Fixes] bNavMeshObstacleStaleRef` (default `true`) — fixes a crash when a queued navmesh obstacle or door reference is no longer valid

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.22.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.21.0...v7.22.0) (2026-12-26)

### Features

* add a queued light to the scene only once ([#143](https://github.com/alandtse/EngineFixesSkyrim64/issues/143)) ([54923f7](https://github.com/alandtse/EngineFixesSkyrim64/commit/54923f7a00c929a97f4a2e543f9d952d9a00ebb6))
* clear casting lights left without a caster ([#138](https://github.com/alandtse/EngineFixesSkyrim64/issues/138)) ([e82bc9e](https://github.com/alandtse/EngineFixesSkyrim64/commit/e82bc9eccfb2a158661e9657d81d7fb248e0cad5))
* drop shadow lights nobody holds any more ([#144](https://github.com/alandtse/EngineFixesSkyrim64/issues/144)) ([7343176](https://github.com/alandtse/EngineFixesSkyrim64/commit/73431769d2b5dec02b9712fa15ae676bec2e0d7b))
* fix the loader extra data deadlock ([#141](https://github.com/alandtse/EngineFixesSkyrim64/issues/141)) ([6810b1f](https://github.com/alandtse/EngineFixesSkyrim64/commit/6810b1fa43eab870bce41ff66ee643a1e5e31e0d))
* hang a Light effect's light on its own art ([#142](https://github.com/alandtse/EngineFixesSkyrim64/issues/142)) ([164e292](https://github.com/alandtse/EngineFixesSkyrim64/commit/164e292320f598722aa20887c01cf9d2941d8611))

### Bug Fixes

* erase a light when a chained hook throws ([#140](https://github.com/alandtse/EngineFixesSkyrim64/issues/140)) ([a1ab5bf](https://github.com/alandtse/EngineFixesSkyrim64/commit/a1ab5bf60544ced3044900d168e96f2e4a8ebd5f))
* guard null effect textures on 1.7.104 ([#139](https://github.com/alandtse/EngineFixesSkyrim64/issues/139)) ([8c71d76](https://github.com/alandtse/EngineFixesSkyrim64/commit/8c71d76ad03ba080286f4e7de4cc27c1ed01145c))


### New Settings

* `[Fixes] bForgottenShadowLight` (default `true`) — fixes shadow lights staying in the scene, lit and casting, after the object or spell they belong to is gone
* `[Fixes] bLightAddedTwice` (default `true`) — fixes a new light being added to the scene twice in one frame, which lights twice as strongly and leaves a shadow light behind
* `[Fixes] bLightEffectOwnArt` (default `true`) — fixes a Light effect's light, such as Candlelight's, hanging on another effect of the same body after a load
* `[Fixes] bLoaderExtraDataDeadlock` (default `true`) — fixes a permanent hang when a reference's saved extra data is read back while its body is still loading
* `[Fixes] bOrphanedCastingLight` (default `true`) — fixes a casting light left in the scene when its caster's body goes mid-cast

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.21.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.20.1...v7.21.0) (2026-12-24)

### Features

* **vr:** fix loading menu render target race ([#137](https://github.com/alandtse/EngineFixesSkyrim64/issues/137)) ([6101a37](https://github.com/alandtse/EngineFixesSkyrim64/commit/6101a37383b41f6ce9f1e525cb3f471a167f28b5))
* **vr:** stop sun caster list race on cell load ([#136](https://github.com/alandtse/EngineFixesSkyrim64/issues/136)) ([a41867d](https://github.com/alandtse/EngineFixesSkyrim64/commit/a41867d7df7266c6ee5d6b077e3dc16316b6d92b))

### Bug Fixes

* accept low-mapped plugin vfuncs on Wine ([#135](https://github.com/alandtse/EngineFixesSkyrim64/issues/135)) ([99b963c](https://github.com/alandtse/EngineFixesSkyrim64/commit/99b963c785c2ec59d6de04ec8fbf8950f1aa48ff)), closes [#96](https://github.com/alandtse/EngineFixesSkyrim64/issues/96)


### New Settings

* `[Fixes] bVRLoadingMenuClearRace` (default `true`) — (VR-only) fixes a loading menu on a job thread (e.g. console coc) clearing menu render targets while the render thread is drawing
* `[Fixes] bVRSunCasterListRace` (default `true`) — (VR-only) fixes a race when a cell change (e.g. console coc) clears the sun shadow caster lists while shadow jobs are still filling them

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.20.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.20.0...v7.20.1) (2026-12-21)

### Bug Fixes

* **vr:** allow hooked Display on main-menu popups ([#134](https://github.com/alandtse/EngineFixesSkyrim64/issues/134)) ([ab64dee](https://github.com/alandtse/EngineFixesSkyrim64/commit/ab64deee6639636c2565c2c4ee1bec4b293e6ac5))

## [7.20.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.19.0...v7.20.0) (2026-12-19)

### Features

* bound foot IK cache growth ([#128](https://github.com/alandtse/EngineFixesSkyrim64/issues/128)) ([21bf1e3](https://github.com/alandtse/EngineFixesSkyrim64/commit/21bf1e3a1a31745b8c693b90de50cd1ea46af0af))
* guard null portal graph in occlusion test ([#131](https://github.com/alandtse/EngineFixesSkyrim64/issues/131)) ([0ff01f6](https://github.com/alandtse/EngineFixesSkyrim64/commit/0ff01f6b25b151609457c151546df2ee3467a60c))

### Refactors

* use CommonLib accessors for engine data ([#132](https://github.com/alandtse/EngineFixesSkyrim64/issues/132)) ([e000f3a](https://github.com/alandtse/EngineFixesSkyrim64/commit/e000f3af17e9ebb5ca43e2485609e38c63c57dad))


### New Settings

* `[Fixes] bOcclusionNullPortalGraphGuard` (default `true`) — guards the portal graph occlusion shape test against a null portal graph while a cell change is in flight
* `[Fixes] bFootIkCacheLifetime` (default `true`) — fixes a use-after-free in the foot IK raycast cache by reserving capacity up front and refusing growth past it

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.19.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.18.0...v7.19.0) (2026-12-18)

### Features

* guard null array in SubmitCullResults ([#129](https://github.com/alandtse/EngineFixesSkyrim64/issues/129)) ([d901fbc](https://github.com/alandtse/EngineFixesSkyrim64/commit/d901fbc8a2a5774babd46ad4331585df9f057b3a))


### New Settings

* `[Fixes] bSubmitCullResultsNullArrayGuard` (default `true`) — guards BSCullingProcess::SubmitCullResults against a null object array passed while a cell change is in flight

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.18.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.17.3...v7.18.0) (2026-12-16)

### Features

* **vr:** fit sun shadow cascades to HMD view ([#126](https://github.com/alandtse/EngineFixesSkyrim64/issues/126)) ([146fc6f](https://github.com/alandtse/EngineFixesSkyrim64/commit/146fc6ff20dffc87485546d06f316cce9d91ce02)), closes [alandtse/open-shaders#1526](https://github.com/alandtse/open-shaders/issues/1526)

### Refactors

* use REL::verify_code for patch checks ([#127](https://github.com/alandtse/EngineFixesSkyrim64/issues/127)) ([28b4794](https://github.com/alandtse/EngineFixesSkyrim64/commit/28b47943779b096cc6156936c1831de63b76090d))


### New Settings

* `[Fixes] bVRShadowCascadeFrustum` (default `true`) — (VR-only) fixes sun shadow cascades leaving out the bottom of the asymmetric HMD view (sunlight showing through walls); fits the cascades to the widened view frustum

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.17.3](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.17.2...v7.17.3) (2026-12-13)

### Bug Fixes

* raise the deferred light free cap ([#124](https://github.com/alandtse/EngineFixesSkyrim64/issues/124)) ([6b4de07](https://github.com/alandtse/EngineFixesSkyrim64/commit/6b4de07aab9a21e4e46cf97c81c1dd00423d833c))

## [7.17.2](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.17.1...v7.17.2) (2026-12-13)

### Bug Fixes

* run preload setup once on flat runtimes ([#123](https://github.com/alandtse/EngineFixesSkyrim64/issues/123)) ([37b711c](https://github.com/alandtse/EngineFixesSkyrim64/commit/37b711cdadd691c7e18579d61052e2792bceb5c4))

## [7.17.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.17.0...v7.17.1) (2026-12-11)

### Bug Fixes

* **render:** preserve shader cache flags ([#121](https://github.com/alandtse/EngineFixesSkyrim64/issues/121)) ([e63f071](https://github.com/alandtse/EngineFixesSkyrim64/commit/e63f071a9a7b734db17001a3b4abd4fb5c098194))

## [7.17.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.16.2...v7.17.0) (2026-12-10)

### Features

* clear removed lights from surface lists ([#120](https://github.com/alandtse/EngineFixesSkyrim64/issues/120)) ([c0135cc](https://github.com/alandtse/EngineFixesSkyrim64/commit/c0135cc4b80cc238b9911f4212a02c46ccb1d174))


### New Settings

* `[Fixes] bRemovedLightSurfaceLists` (default `true`) — fixes a light the scene removed still lighting the floors and walls it touched while something else holds it

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.16.2](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.16.1...v7.16.2) (2026-11-30)

### Bug Fixes

* align stack in shadow map hook ([#118](https://github.com/alandtse/EngineFixesSkyrim64/issues/118)) ([a62fffa](https://github.com/alandtse/EngineFixesSkyrim64/commit/a62fffaa3462d35fd1ffec7cd3c9b0c6c2f9236a))

## [7.16.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.16.0...v7.16.1) (2026-11-30)

### Bug Fixes

* **vr:** gate tangent fix on address library ([#117](https://github.com/alandtse/EngineFixesSkyrim64/issues/117)) ([11af98c](https://github.com/alandtse/EngineFixesSkyrim64/commit/11af98c3429d1417bbc078283ea86393a9b1bd4f))

## [7.16.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.15.1...v7.16.0) (2026-11-29)

### Features

* cover tangent builder on all runtimes ([#115](https://github.com/alandtse/EngineFixesSkyrim64/issues/115)) ([e1df149](https://github.com/alandtse/EngineFixesSkyrim64/commit/e1df149bab9ef3af99b9be81038c01b822691c6f))
* guard null navmesh obstacle clone ([#113](https://github.com/alandtse/EngineFixesSkyrim64/issues/113)) ([f6f4b2e](https://github.com/alandtse/EngineFixesSkyrim64/commit/f6f4b2e829fcf115fc75d8021ae8d90447fa2ca7))
* **vr:** fix tangent builder signed indices ([#114](https://github.com/alandtse/EngineFixesSkyrim64/issues/114)) ([1ffd284](https://github.com/alandtse/EngineFixesSkyrim64/commit/1ffd28417d0750f27c2cd81f2b70f429b33d5ff5))

### Bug Fixes

* **combat:** hook every GetCombatGroup getter ([#116](https://github.com/alandtse/EngineFixesSkyrim64/issues/116)) ([9e1aaa9](https://github.com/alandtse/EngineFixesSkyrim64/commit/9e1aaa927bb58a1907a0b15d3fac854090216c89))


### New Settings

* `[Fixes] bTangentSpaceSignedIndexCrash` (default `true`) — fixes the tangent-space builder corrupting memory above 32768 vertices and hanging above 65535 vertices
* `[Fixes] bNavMeshObstacleNullGuard` (default `true`) — guards the navmesh obstacle processor against a null-pointer crash when a neighbouring navmesh could not be loaded

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.15.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.15.0...v7.15.1) (2026-11-24)

### Bug Fixes

* log ignored custom toml overrides ([#111](https://github.com/alandtse/EngineFixesSkyrim64/issues/111)) ([c774ac6](https://github.com/alandtse/EngineFixesSkyrim64/commit/c774ac6eaaa7a92d93497908e872feedcc0587d6))

## [7.15.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.14.0...v7.15.0) (2026-11-23)

### Features

* stabilize alpha ordering ([#110](https://github.com/alandtse/EngineFixesSkyrim64/issues/110)) ([3ab9740](https://github.com/alandtse/EngineFixesSkyrim64/commit/3ab974016e90ef37d2aa444e39fc035ac5405913))


### New Settings

* `[Fixes] bAlphaDistanceSort` (default `true`) — stabilizes overlapping transparent bounds during camera turns using camera-distance sorting; changes require a restart

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.14.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.13.0...v7.14.0) (2026-11-20)

### Features

* guard duplicate alpha pass-list pushes ([b351c5f](https://github.com/alandtse/EngineFixesSkyrim64/commit/b351c5fdbc75b6868987b84a8e83f5bbea6dfba8))

### Bug Fixes

* guard stale load form and package data ([893ac91](https://github.com/alandtse/EngineFixesSkyrim64/commit/893ac91818bb0fa6ebe6395302c5113a10f82695))
* **vr:** draw Console in main-menu render order ([6d9f81c](https://github.com/alandtse/EngineFixesSkyrim64/commit/6d9f81c8b39c40502c349e5c7d74f49578288eb0))


### New Settings

* `[Fixes] bAlphaPassListDuplicatePush` (default `true`) — drops a re-push of a render pass that is still queued in a linked alpha geometry group, which would otherwise truncate the queue and make other transparent geometry vanish
* `[Fixes] bLoadFormDataStaleFormCrash` (default `true`) — fixes a crash when a queued load entry caches a form pointer that is freed before use
* `[Fixes] bPackageDataTargetTypeMismatchCrash` (default `true`) — fixes a crash when a package procedure reads a non-target package data input as a target

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.13.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.12.0...v7.13.0) (2026-10-31)

### Features

* **vr:** fix main-menu MessageBox render order ([#105](https://github.com/alandtse/EngineFixesSkyrim64/issues/105)) ([0fa7f26](https://github.com/alandtse/EngineFixesSkyrim64/commit/0fa7f26071fe34b861f5220a51355dfecea271cb))

### Bug Fixes

* guard alpha group ordered node null ([#104](https://github.com/alandtse/EngineFixesSkyrim64/issues/104)) ([fcbe026](https://github.com/alandtse/EngineFixesSkyrim64/commit/fcbe0265afd2ea69d7f4cda18a39988c34b4d0d6))


### New Settings

* `[Fixes] bAlphaGroupOrderedNodeNullCrash` (default `true`) — guards the alpha-group accumulate step against a null-pointer crash when a queued geometry has lost its BSOrderedNode ancestor; the geometry's own bound is used instead
* `[Fixes] bMessageBoxMainMenu` (default `true`) — (VR-only) fixes MessageBox dialogs not being drawn on the main-menu VR UI quad; preserves modal and input order
* `[Fixes] bMessageBoxMainMenuTest` (default `false`) — (VR-only) shows one main-menu MessageBox per launch for testing; independent of bMessageBoxMainMenu

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.12.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.11.0...v7.12.0) (2026-10-25)

### Features

* guard dynamic DOF null parent cell ([#98](https://github.com/alandtse/EngineFixesSkyrim64/issues/98)) ([7935035](https://github.com/alandtse/EngineFixesSkyrim64/commit/7935035c87cd790b1cc1759cb766398d2610bfa4))

### Bug Fixes

* guard all cached-shader restore sites ([#102](https://github.com/alandtse/EngineFixesSkyrim64/issues/102)) ([7f0ef64](https://github.com/alandtse/EngineFixesSkyrim64/commit/7f0ef648d81660cab49bdfbce88efc39150c07d9))
* release all held mouse buttons on menu open ([#99](https://github.com/alandtse/EngineFixesSkyrim64/issues/99)) ([816d74f](https://github.com/alandtse/EngineFixesSkyrim64/commit/816d74f10846fde1251c36b1ee1171c69e823cc5))


### New Settings

* `[Fixes] bDynamicDOFNullParentCellCrash` (default `true`) — fixes a crash in PlayerCharacter::UpdateDynamicDOF when the player's parent cell is null, e.g. mid cell transition

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.11.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.10.0...v7.11.0) (2026-10-14)

### Features

* serialise job list 7 users ([#95](https://github.com/alandtse/EngineFixesSkyrim64/issues/95)) ([3ba7c3d](https://github.com/alandtse/EngineFixesSkyrim64/commit/3ba7c3d5e8a129b1a9c5b1c96cf4c91c8805a524))

### Bug Fixes

* accept exe vfuncs at the preferred base ([#96](https://github.com/alandtse/EngineFixesSkyrim64/issues/96)) ([538446c](https://github.com/alandtse/EngineFixesSkyrim64/commit/538446c1641e3ade786e282fef0bc1fa8a461b74))
* **renderpass:** read frame counter on AE 1.7.99+ ([#92](https://github.com/alandtse/EngineFixesSkyrim64/issues/92)) ([ab9518e](https://github.com/alandtse/EngineFixesSkyrim64/commit/ab9518e3c7ba6178636b07f35f95cc9c9d8b14d2))
* replace std::mutex with a spinlock ([#91](https://github.com/alandtse/EngineFixesSkyrim64/issues/91)) ([4183d19](https://github.com/alandtse/EngineFixesSkyrim64/commit/4183d19228d88bf1aa40866dc9d278b239d90e18))

### Refactors

* share the module range check emitter ([#97](https://github.com/alandtse/EngineFixesSkyrim64/issues/97)) ([ae211fd](https://github.com/alandtse/EngineFixesSkyrim64/commit/ae211fd74c00ac80cb611cf93fd771f4fe17b645))


### New Settings

* `[Fixes] bJobListRace` (default `true`) — fixes a crash or hang when the sleep/wait update and a job thread use the same job list at once

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.10.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.9.0...v7.10.0) (2026-10-03)

### Features

* **renderpass:** register the scene-light storage contract with InstalledFixes ([#88](https://github.com/alandtse/EngineFixesSkyrim64/issues/88)) ([4afd6cb](https://github.com/alandtse/EngineFixesSkyrim64/commit/4afd6cbaff89126544a69891d5ce16ebf5a270bd))

### Bug Fixes

* **combat:** guard GetCombatGroup stale pointer ([#81](https://github.com/alandtse/EngineFixesSkyrim64/issues/81)) ([b34c384](https://github.com/alandtse/EngineFixesSkyrim64/commit/b34c384744a3f0d8ed6c338d802fe3543c3960f2))
* defer plain light destruction off-thread ([#87](https://github.com/alandtse/EngineFixesSkyrim64/issues/87)) ([e0ac97c](https://github.com/alandtse/EngineFixesSkyrim64/commit/e0ac97c830ca61d134d391e9e1c395d031963d4a))

### Refactors

* adopt EF_INSTALLED across all fixes ([#89](https://github.com/alandtse/EngineFixesSkyrim64/issues/89)) ([42ad040](https://github.com/alandtse/EngineFixesSkyrim64/commit/42ad0406964e5eeabb278ad908abd0673af298e0))


### New Settings

* `[Fixes] bCombatGroupStalePointerCrash` (default `true`) — guards Actor::GetCombatGroup against handing back a stale/implausible pointer when read off the main thread during a combat-group reassignment race

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.9.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.8.1...v7.9.0) (2026-09-23)

### Features

* **render:** defer shadow light frees off-thread ([#83](https://github.com/alandtse/EngineFixesSkyrim64/issues/83)) ([e42ff03](https://github.com/alandtse/EngineFixesSkyrim64/commit/e42ff03018cff816816507b0ec3450955ca51133))
* **render:** guard alpha group and cull pool ([#82](https://github.com/alandtse/EngineFixesSkyrim64/issues/82)) ([b5219c7](https://github.com/alandtse/EngineFixesSkyrim64/commit/b5219c7ccea9d4abfec1ab5e83e22cecbe741d0e))

### Bug Fixes

* **render:** move shadowmap scratch storage to unk08 ([#86](https://github.com/alandtse/EngineFixesSkyrim64/issues/86)) ([2c670d9](https://github.com/alandtse/EngineFixesSkyrim64/commit/2c670d930aef993d21105f938498c9d6ef520d88)), closes [#79](https://github.com/alandtse/EngineFixesSkyrim64/issues/79) [pre-#79](https://github.com/alandtse/pre-/issues/79)


### New Settings

* `[Fixes] bBatchRendererAlphaGeometryGroupOverflow` (default `true`) — guards StartGroupingAlphas' unbounded alpha-group slot allocator against writing past the array once iBatchRendererAlphaGeometryGroupLimit groups are live
* `[Fixes] iBatchRendererAlphaGeometryGroupLimit` (default `0`) — max live alpha-sorted render groups per frame before new ones are dropped; 0 = array capacity (512, VR 1024) minus a margin, larger values are clamped
* `[Fixes] bCullingProcessAppendVirtualPoolGuard` (default `true`) — guards BSCullingProcess::AppendVirtual against a null write when its shadow-caster free pool is exhausted; the append is dropped
* `[Fixes] bShadowLightCrossThreadFreeCrash` (default `true`) — fixes a crash when a shadow light released on a job thread, e.g. by the console coc command, is freed while the render thread still uses it; frees are deferred to the end of the frame

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.8.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.8.0...v7.8.1) (2026-09-13)

### Bug Fixes

* **renderpass:** size the scene-light array to the engine's contract ([#80](https://github.com/alandtse/EngineFixesSkyrim64/issues/80)) ([d34ffed](https://github.com/alandtse/EngineFixesSkyrim64/commit/d34ffedec82c45637a154547173983dce572b194))

## [7.8.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.7.1...v7.8.0) (2026-09-07)

### Features

* **vr:** guard CloseHandlers against bad handlers ([#72](https://github.com/alandtse/EngineFixesSkyrim64/issues/72)) ([789674b](https://github.com/alandtse/EngineFixesSkyrim64/commit/789674b8ac2b032eaf3ecde44a134c070498cca7))

### Bug Fixes

* guard SE/AE render-pass reads (UAF) ([#76](https://github.com/alandtse/EngineFixesSkyrim64/issues/76)) ([2d38604](https://github.com/alandtse/EngineFixesSkyrim64/commit/2d38604228f31d8e9eea8ff0b97886df4b1b6fa8))
* **memory:** restore safer TBB deallocation ([#73](https://github.com/alandtse/EngineFixesSkyrim64/issues/73)) ([4ab2f1d](https://github.com/alandtse/EngineFixesSkyrim64/commit/4ab2f1dc6c38bd6cfc35679792165a04872857e1))
* **vr:** guard render-pass iterator reads ([#75](https://github.com/alandtse/EngineFixesSkyrim64/issues/75)) ([d8e200b](https://github.com/alandtse/EngineFixesSkyrim64/commit/d8e200b6902d109417f2b64d445b704128b0cc46))


### New Settings

* `[Fixes] bMapMenuCloseHandlersNullGuard` (default `true`) — (VR-only) guards MapMenu::CloseHandlers' 5-slot input-handler teardown loop against a null or torn/not-yet-constructed handler pointer

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.7.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.7.0...v7.7.1) (2026-09-01)

### Bug Fixes

* stop writing GC cleanup patch's sentinel byte ([#71](https://github.com/alandtse/EngineFixesSkyrim64/issues/71)) ([75602b8](https://github.com/alandtse/EngineFixesSkyrim64/commit/75602b88a7674db2bd3438906fa24662332a07dc))

## [7.7.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.6.4...v7.7.0) (2026-09-01)

### Features

* port Papyrus GC array/object cleanup bug fix ([#70](https://github.com/alandtse/EngineFixesSkyrim64/issues/70)) ([92ddaef](https://github.com/alandtse/EngineFixesSkyrim64/commit/92ddaef14fd4b2f6f3281e12f0e634a1bc4ed6b1))


### New Settings

* `[Fixes] bGCArrayCleanupBug` (default `true`) — fixes the Papyrus VM's incremental garbage collector sometimes exiting its array/object cleanup loop after a single entry, forgoing the rest of its time budget and causing progressive script lag/hitches

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.6.4](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.6.3...v7.6.4) (2026-08-29)

### Bug Fixes

* **ae:** skip redundant double-Release COM teardown ([11cad2e](https://github.com/alandtse/EngineFixesSkyrim64/commit/11cad2e8e3ea77ac9cb7608b5a2b5edebfa70b7b)), closes [63-#67](https://github.com/alandtse/63-/issues/67)


### New Settings

* `[Fixes] bDoubleReleaseTripleComPtrTeardown` (default `true`) — (AE-only) fixes a use-after-free crash from a vanilla engine resource wrapper releasing its owned COM pointers twice

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.6.3](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.6.2...v7.6.3) (2026-08-29)

### Bug Fixes

* add 1.7.104 offsets to SubIndexTriShape guard ([7e903f5](https://github.com/alandtse/EngineFixesSkyrim64/commit/7e903f5d29c65125cb71de9e79715b62755592ff))
* guard BSBatchRenderer shader dispatch UAF ([3f834fe](https://github.com/alandtse/EngineFixesSkyrim64/commit/3f834fe687dbe592fa9a5d27243c430904f88942))
* relocate culling/scenegraph guards ([70f51e8](https://github.com/alandtse/EngineFixesSkyrim64/commit/70f51e8a905754eb26f0830288eb3208bc8782c8))
* **vr:** guard MistMenu VR avatar-node null crash ([336e38c](https://github.com/alandtse/EngineFixesSkyrim64/commit/336e38cda98a43e518acce7b851c518764aefc33))


### New Settings

* `[Fixes] bBatchRendererShaderTechniqueUAF` (default `true`) — guards BSBatchRenderer's per-pass shader technique dispatch against a freed or reused shader vftable
* `[Fixes] bMistMenuVRAvatarNodeNullCrash` (default `true`) — (VR-only) guards MistMenu's per-frame HMD/hand avatar-node transform update against a null-pointer crash when a cached node pointer isn't populated

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.6.2](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.6.1...v7.6.2) (2026-08-27)

### Bug Fixes

* order alpha-test guards ([#50](https://github.com/alandtse/EngineFixesSkyrim64/issues/50)) ([f9682ef](https://github.com/alandtse/EngineFixesSkyrim64/commit/f9682efd493cccc25d5f6143e67be4aaa3a66eed))

## [7.6.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.6.0...v7.6.1) (2026-08-24)

### Bug Fixes

* correct VR flags02 offset in havok load init ([#60](https://github.com/alandtse/EngineFixesSkyrim64/issues/60)) ([2fa607c](https://github.com/alandtse/EngineFixesSkyrim64/commit/2fa607cb9e64884711ce4cb83f01a3318c416f93))
* null-check BSSubIndexTriShape alloc/accessors ([#58](https://github.com/alandtse/EngineFixesSkyrim64/issues/58)) ([d6afc29](https://github.com/alandtse/EngineFixesSkyrim64/commit/d6afc291f15c0b353ce5441356660c05c3963bc2))
* **vr:** correct weapon block scaling patch site ([#59](https://github.com/alandtse/EngineFixesSkyrim64/issues/59)) ([bbb579f](https://github.com/alandtse/EngineFixesSkyrim64/commit/bbb579f693c0ff2ae95dc36d79e3797098572336))


### New Settings

* `[Fixes] bSubIndexTriShapeCreateNullCrash` (default `true`) — fixes rare crashes when a mesh/LOD sub-shape is null: an allocation failure under memory pressure, or an out-of-range/freed segment lookup during terrain/water LOD updates

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.6.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.5.0...v7.6.0) (2026-08-23)

### Features

* add native SKSEPlugin_Preload export ([#54](https://github.com/alandtse/EngineFixesSkyrim64/issues/54)) ([77a7d95](https://github.com/alandtse/EngineFixesSkyrim64/commit/77a7d956d5ec5de83df61a9a0531085324471230))

### Bug Fixes

* **ae1799:** correct offsets, bump CommonLib ([#53](https://github.com/alandtse/EngineFixesSkyrim64/issues/53)) ([b848eab](https://github.com/alandtse/EngineFixesSkyrim64/commit/b848eab4e1ed0ed035c729c533bee32d8cf23cda))
* null-check EffectShaderData texture pointer ([#57](https://github.com/alandtse/EngineFixesSkyrim64/issues/57)) ([31a2483](https://github.com/alandtse/EngineFixesSkyrim64/commit/31a248320058b6bc050b4e3b450cbf18d5678f1f))
* **shader:** resolve AE texture patch via vtable ([#52](https://github.com/alandtse/EngineFixesSkyrim64/issues/52)) ([23794f2](https://github.com/alandtse/EngineFixesSkyrim64/commit/23794f253ae85be5b4b6e7ce54b4115bc5176102))


### New Settings

* `[Fixes] bEffectShaderDataNullTextureCrash` (default `true`) — fixes a crash when an effect shader has a null base or palette texture assigned

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.5.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.9...v7.5.0) (2026-08-21)

### Features

* add support for AE 1.7.99 ([#51](https://github.com/alandtse/EngineFixesSkyrim64/issues/51)) ([eb98b33](https://github.com/alandtse/EngineFixesSkyrim64/commit/eb98b3337b2c6994e8a3cbdac94571fe848de59d))

## [7.4.9](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.8...v7.4.9) (2026-08-16)

### Bug Fixes

* actor value clear/set write-lock race crash ([#37](https://github.com/alandtse/EngineFixesSkyrim64/issues/37)) ([7d6ac8b](https://github.com/alandtse/EngineFixesSkyrim64/commit/7d6ac8b0404500076292976a0da3c16fc6f1f1f2)), closes [skyrim_vr_address_library#176](https://github.com/alandtse/skyrim_vr_address_library/issues/176) [skyrim_vr_address_library#176](https://github.com/alandtse/skyrim_vr_address_library/issues/176)
* **ae:** null-check landscape blend textures ([#36](https://github.com/alandtse/EngineFixesSkyrim64/issues/36)) ([f59c1a7](https://github.com/alandtse/EngineFixesSkyrim64/commit/f59c1a74a7ebdd7c7a595d49516e6ec37bfd109f))
* bounds-check keyboard poll scancode index ([#33](https://github.com/alandtse/EngineFixesSkyrim64/issues/33)) ([585a3a4](https://github.com/alandtse/EngineFixesSkyrim64/commit/585a3a4577a9ec121e1cb8424a21dd42c6eb3147))
* null-check camera rigidbody in havok cb ([#34](https://github.com/alandtse/EngineFixesSkyrim64/issues/34)) ([ac309e4](https://github.com/alandtse/EngineFixesSkyrim64/commit/ac309e4d6ddfe9c2d40bf12126b9eccdd3ed6279))
* null-check texture ptr in SetupTexture ([#35](https://github.com/alandtse/EngineFixesSkyrim64/issues/35)) ([8a9b7c0](https://github.com/alandtse/EngineFixesSkyrim64/commit/8a9b7c0b762f298ad74fb358e927f524378ce60b))
* **vr:** guard Havok mesh materials ([#39](https://github.com/alandtse/EngineFixesSkyrim64/issues/39)) ([8141669](https://github.com/alandtse/EngineFixesSkyrim64/commit/814166985381855907514da1bd699bcf95525211))
* **vr:** guard two new scene-graph UAF sites found via soak testing ([#47](https://github.com/alandtse/EngineFixesSkyrim64/issues/47)) ([a2d0ba8](https://github.com/alandtse/EngineFixesSkyrim64/commit/a2d0ba89a0c74d05e095058e4d4dfbaa642dab6c))
* **vr:** harden streamed scene lifetime ([#38](https://github.com/alandtse/EngineFixesSkyrim64/issues/38)) ([1c94ef4](https://github.com/alandtse/EngineFixesSkyrim64/commit/1c94ef4f94d30986d1f57a0aa1097ad42fa2964d))
* **vr:** validate loaded vtable slots, guard second AttachSubtree dispatch ([#48](https://github.com/alandtse/EngineFixesSkyrim64/issues/48)) ([1fb4cf3](https://github.com/alandtse/EngineFixesSkyrim64/commit/1fb4cf3d584e4109b01099b08b61a4d4867b6758)), closes [#43](https://github.com/alandtse/EngineFixesSkyrim64/issues/43)


### New Settings

* `[Fixes] bAcousticSpaceListenerNullRigidBodyCrash` (default `true`) — fixes a crash when a Havok entity is removed from the world while the player camera has no collision body attached
* `[Fixes] bActorValueStorageClearRaceCrash` (default `true`) — fixes a race between clearing an actor's base value cache and setting a base value that can crash with a null-pointer write
* `[Fixes] bBatchRendererRenderPassArrayUAF` (default `true`) — guards BSBatchRenderer render-pass array writes when a stale technique lookup resolves to a null-derived low address
* `[Fixes] bCullingFreedObjectCrash` (default `true`) — guards cull traversal against dispatch through a scene object's freed or reused vftable during cell streaming
* `[Fixes] bKeyboardPollScancodeOOBCrash` (default `true`) — fixes a crash in BSWin32KeyboardDevice::Poll caused by an unbounded array index when DirectInput returns a malformed keyboard scancode
* `[Fixes] bLightingShaderLandscapeTextureCrash` (default `true`) — (AE-only) fixes a crash in BSLightingShader::SetupMaterial's inlined landscape texture blending caused by binding a null texture pointer without a null check
* `[Fixes] bLightingShaderNullTextureCrash` (default `true`) — fixes a crash in BSLightingShader::SetupMaterial caused by binding a null texture pointer without a null check
* `[Fixes] bSceneGraphDetachFreedCrash` (default `true`) — guards recursive scene-graph detach traversal against freed or reused nodes during cell teardown
* `[Fixes] bHavokMaterialLookupGuard` (default `true`) — (VR-only) validates compressed-mesh material lookup results before Skyrim dereferences the material table

The full settings reference, including the release each setting first appeared in, is in [SETTINGS.md](SETTINGS.md).

## [7.4.8](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.7...v7.4.8) (2026-07-07)

### Bug Fixes

* **vr:** perks lost on load ([#28](https://github.com/alandtse/EngineFixesSkyrim64/issues/28)) ([dbea6b6](https://github.com/alandtse/EngineFixesSkyrim64/commit/dbea6b6860655c53e47b0f25965eb7106d57af21)), closes [alandtse/CommonLibVR#210](https://github.com/alandtse/CommonLibVR/issues/210) [pre-#152](https://github.com/alandtse/pre-/issues/152) [#19](https://github.com/alandtse/EngineFixesSkyrim64/issues/19)

## [7.4.7](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.6...v7.4.7) (2026-07-06)

### Bug Fixes

* console save deadlock off the main thread ([#26](https://github.com/alandtse/EngineFixesSkyrim64/issues/26)) ([89af145](https://github.com/alandtse/EngineFixesSkyrim64/commit/89af145f7aa336860ba5cce9352afad1a0fb5882))
* **vr:** conditioned ability deadlock after load ([#25](https://github.com/alandtse/EngineFixesSkyrim64/issues/25)) ([65ebbe6](https://github.com/alandtse/EngineFixesSkyrim64/commit/65ebbe6eb12e66ad78b047309d30deaccc2b03ed))
* **vr:** guard BSOpenVR hand-index null deref ([#23](https://github.com/alandtse/EngineFixesSkyrim64/issues/23)) ([f02f0ad](https://github.com/alandtse/EngineFixesSkyrim64/commit/f02f0ad668555441c7db1b9b277889ce14a649f8))

## [7.4.6](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.5...v7.4.6) (2026-06-14)

### Bug Fixes

* **settings:** self-heal EngineFixes.toml; add missing keys ([#20](https://github.com/alandtse/EngineFixesSkyrim64/issues/20)) ([aabad52](https://github.com/alandtse/EngineFixesSkyrim64/commit/aabad521e1ecb7f3926ee46d3c6daae817114836))

## [7.4.5](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.4...v7.4.5) (2026-06-09)

### Bug Fixes

* catch second site lockpick nullptr ctd ([#17](https://github.com/alandtse/EngineFixesSkyrim64/issues/17)) ([62d3dc7](https://github.com/alandtse/EngineFixesSkyrim64/commit/62d3dc70b75f76605d5e0a73bf71fbfcf7e1ee37))

## [7.4.4](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.3...v7.4.4) (2026-06-08)

### Bug Fixes

* **vr:** guard LockpickingMenu against unloaded models ([#16](https://github.com/alandtse/EngineFixesSkyrim64/issues/16)) ([3f369f3](https://github.com/alandtse/EngineFixesSkyrim64/commit/3f369f34c0be9890da8df0d6a312209928d97797))

## [7.4.3](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.2...v7.4.3) (2026-06-08)

### Bug Fixes

* **renderpass:** use pad44 as quarantine sentinel ([#15](https://github.com/alandtse/EngineFixesSkyrim64/issues/15)) ([90777d7](https://github.com/alandtse/EngineFixesSkyrim64/commit/90777d717cb1c5da477ed65657d23944305eaadd))
* **vr:** ability-condition throttle gate ([#14](https://github.com/alandtse/EngineFixesSkyrim64/issues/14)) ([4e5d770](https://github.com/alandtse/EngineFixesSkyrim64/commit/4e5d7709488f66580c782636b6399c85e4866b0e))

## [7.4.2](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.1...v7.4.2) (2026-06-07)

### Bug Fixes

* **renderpass:** defer BSRenderPass free to fix render-thread UAF ([#11](https://github.com/alandtse/EngineFixesSkyrim64/issues/11)) ([211d5f9](https://github.com/alandtse/EngineFixesSkyrim64/commit/211d5f92a5ce7dd2974affb4757c10f632dec3ab)), closes [#1601](https://github.com/alandtse/EngineFixesSkyrim64/issues/1601)

## [7.4.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.4.0...v7.4.1) (2026-06-04)

### Bug Fixes

* **vr:** correct cosave save path and enlarge trampoline pool ([#9](https://github.com/alandtse/EngineFixesSkyrim64/issues/9)) ([a0bf6b8](https://github.com/alandtse/EngineFixesSkyrim64/commit/a0bf6b8e7b66e9a669ad5e491036e6ec39962de5))

## [7.4.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.3.0...v7.4.0) (2026-06-04)

### Features

* guard Sky::UpdateClouds against null cloud object ([#6](https://github.com/alandtse/EngineFixesSkyrim64/issues/6)) ([ae56e78](https://github.com/alandtse/EngineFixesSkyrim64/commit/ae56e782de33e8e3ed959674ac6b985c6d9b987a))
* **VR:** guard CopyBoneTransform against null-ptr crash on missing bone ([#3](https://github.com/alandtse/EngineFixesSkyrim64/issues/3)) ([08b8d0e](https://github.com/alandtse/EngineFixesSkyrim64/commit/08b8d0ec854c8c3fd027d67674faa62ce482a5f6))

### Bug Fixes

* GetGameSetting NOT FOUND null-deref crash on invalid setting name ([#2](https://github.com/alandtse/EngineFixesSkyrim64/issues/2)) ([f2cadee](https://github.com/alandtse/EngineFixesSkyrim64/commit/f2cadee81a8ce2ebd7692eba54972ea45a723ca3))
* **VR:** faithfully port AbilityConditionBug throttle from EngineFixesVR ([#8](https://github.com/alandtse/EngineFixesSkyrim64/issues/8)) ([6911d51](https://github.com/alandtse/EngineFixesSkyrim64/commit/6911d51485d5e7216503ea475ccd1e2d09f0bbfb))

## [7.3.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.2.1...v7.3.0) (2026-05-02)

### Features

* add BSGraphics::TriShape::Release buffer guard fix ([ed4988b](https://github.com/alandtse/EngineFixesSkyrim64/commit/ed4988ba88d845f7677b0edce45aeb1356031f5c))

### Bug Fixes

* **VR:** pass correct register to AbilityConditionBug hook ([d783600](https://github.com/alandtse/EngineFixesSkyrim64/commit/d783600a65f132a42e9e7d88403b95feed7a9116))

## [7.2.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.2.0...v7.2.1) (2026-04-23)

### Bug Fixes

* **VR:** bWaterflowAnimation addresses ([f6e38fb](https://github.com/alandtse/EngineFixesSkyrim64/commit/f6e38fb7db45055f27586ad05386a91d4623c5d1))

## [7.2.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.1.3...v7.2.0) (2026-04-15)

### Features

* add BSTaskPool null vtable crash fix ([3d545ee](https://github.com/alandtse/EngineFixesSkyrim64/commit/3d545ee893e276714829c6edc979f777342f2b4b))

## [7.1.3](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.1.2...v7.1.3) (2026-04-14)

### Bug Fixes

* **VR:** skip/sleep crashes ([3acc7e7](https://github.com/alandtse/EngineFixesSkyrim64/commit/3acc7e7b15a9850749cf61b65a6ecfdb51011b42))

## [7.1.2](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.1.1...v7.1.2) (2026-04-13)

### Bug Fixes

* **VR:** map crash due to Ambient Specular fix ([40ad37a](https://github.com/alandtse/EngineFixesSkyrim64/commit/40ad37aa6108a7daa6c7dd2387598be05f76efe2))

## [7.1.1](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.1.0...v7.1.1) (2026-04-13)

### Bug Fixes

* **settings:** correct TOML key names for uRefrMainMenuLimit and uRefrLoadedGameLimit ([4adb1c5](https://github.com/alandtse/EngineFixesSkyrim64/commit/4adb1c5576b04f5a7adf1ba6f5d343c775082817))

## [7.1.0](https://github.com/alandtse/EngineFixesSkyrim64/compare/v7.0.20...v7.1.0) (2026-04-12)

### Features

* **fixes:** add VR-only IsPlayerInRegion parent cell null-check ([9adbe1c](https://github.com/alandtse/EngineFixesSkyrim64/commit/9adbe1cba403042a47517d7ecaf327fb14b83be5))
* ngify ([3cb54e0](https://github.com/alandtse/EngineFixesSkyrim64/commit/3cb54e05fe7fc3591533811c55f3a6765df8ebdf))

### Bug Fixes

* **ci:** restore version; fix tag fetch for semantic-release ([c25fdee](https://github.com/alandtse/EngineFixesSkyrim64/commit/c25fdee579f89a2aceadc5c869473edf0dd94bea))
* incorrect detection of a stuck button in the stack ([14af82a](https://github.com/alandtse/EngineFixesSkyrim64/commit/14af82af7e95c52eaff713d9f64d5d0159ed44a5))
* stuck mouse buttons ([3d07280](https://github.com/alandtse/EngineFixesSkyrim64/commit/3d072801d04e3f08406fc78b05b9b702ad5ebd5d))

### Refactors

* **fixes:** use CommonLib enum constants; update CommonLibSSE submodule ([2535e74](https://github.com/alandtse/EngineFixesSkyrim64/commit/2535e74ca21284973b94a47847202c01c5be6c08))
* **memory:** tie ScrapHeap install to MemoryManager setting ([373b455](https://github.com/alandtse/EngineFixesSkyrim64/commit/373b455bce13d3d87985dfbc3e35af817a791023))
