# EngineFixes Settings Reference

Generated from `src/settings_schema.h` and git history by
`scripts/settings_release_notes.py` — do not edit by hand.

The **Since** column is the release that introduced the setting; to binary-search
a regression, disable the settings introduced at or after the first broken release.

## [General]

| Setting | Default | Since | Description |
| --- | --- | --- | --- |
| `bVerboseLogging` | `false` | ≤ 7.0.20 | enable extra log levels |
| `bCleanSKSECoSaves` | `true` | ≤ 7.0.20 | delete SKSE cosaves with no matching saves |

## [Fixes]

| Setting | Default | Since | Description |
| --- | --- | --- | --- |
| `bAcousticSpaceListenerNullRigidBodyCrash` | `true` | 7.4.9 | fixes a crash when a Havok entity is removed from the world while the player camera has no collision body attached |
| `bActorValueStorageClearRaceCrash` | `true` | 7.4.9 | fixes a race between clearing an actor's base value cache and setting a base value that can crash with a null-pointer write |
| `bArcheryDownwardAiming` | `true` | ≤ 7.0.20 | fixes a bug where arrows don't fire properly if you're aiming downward while crouching on a ridge |
| `bBatchRendererAlphaGeometryGroupOverflow` | `true` | 7.9.0 | guards StartGroupingAlphas' unbounded alpha-group slot allocator against writing past the array once iBatchRendererAlphaGeometryGroupLimit groups are live |
| `iBatchRendererAlphaGeometryGroupLimit` | `0` | 7.9.0 | max live alpha-sorted render groups per frame before new ones are dropped; 0 = array capacity (512, VR 1024) minus a margin, larger values are clamped |
| `bCullingProcessAppendVirtualPoolGuard` | `true` | 7.9.0 | guards BSCullingProcess::AppendVirtual against a null write when its shadow-caster free pool is exhausted; the append is dropped |
| `bAlphaGroupOrderedNodeNullCrash` | `true` | 7.13.0 | guards the alpha-group accumulate step against a null-pointer crash when a queued geometry has lost its BSOrderedNode ancestor; the geometry's own bound is used instead |
| `bAlphaPassListDuplicatePush` | `true` | 7.14.0 | drops a re-push of a render pass that is still queued in a linked alpha geometry group, which would otherwise truncate the queue and make other transparent geometry vanish |
| `bAlphaDistanceSort` | `true` | 7.15.0 | stabilizes overlapping transparent bounds during camera turns using camera-distance sorting; changes require a restart |
| `bAnimationLoadSignedCrash` | `true` | ≤ 7.0.20 | fixes a misplaced used of a signed value in animation loading |
| `bBethesdaNetCrash` | `true` | ≤ 7.0.20 | fixes the game crashing on startup if you live somewhere with special characters in the name |
| `bBGSKeywordFormLoadCrash` | `true` | ≤ 7.0.20 | fixes a crash when malformed BGSKeywordForms are loaded by the game |
| `bBSLightingAmbientSpecular` | `true` | ≤ 7.0.20 | fixes bug where light template Directional Ambient Specular & Fresnel Power are sent to BSLightingShader incorrectly |
| `bBSLightingShaderForceAlphaTest` | `true` | ≤ 7.0.20 | fixes object LOD reflections by forcing alpha test flag on when NiAlphaProperty/AlphaTest is true |
| `bBSLightingShaderParallaxBug` | `true` | ≤ 7.0.20 | fixes a bug causing the parallax technique to break if specular is not also set |
| `bBSLightingShaderPropertyShadowMap` | `true` | ≤ 7.0.20 | fixes re-use of render passes when a light has multiple shadow map passes |
| `bBatchRendererRenderPassArrayUAF` | `true` | 7.4.9 | guards BSBatchRenderer render-pass array accesses through a cleared or null-derived pass-list pointer |
| `bBatchRendererShaderTechniqueUAF` | `true` | 7.6.3 | guards BSBatchRenderer's per-pass shader technique dispatch against a freed or reused shader vftable |
| `bBSTaskPoolNullVtableCrash` | `true` | 7.2.0 | fixes a crash in BSTaskPool when an actor is freed while a pathfinding task is still pending |
| `bBSTempEffectNiRTTI` | `true` | ≤ 7.0.20 | fixes a bug where the NiRTTI for this object is not set properly |
| `bCalendarSkipping` | `true` | ≤ 7.0.20 | fixes a bug where the game calendar effectively skips a year if you fast travel too far between 20:00 and 23:99 in-game |
| `bCellInit` | `true` | ≤ 7.0.20 | fixes a rare crash where a form field does not get converted from an id to a pointer |
| `bClimateLoad` | `true` | ≤ 7.0.20 | fixes a bug where the game fails to properly apply sunrise and sunset data from Climate records if you load a saved game in an interior |
| `bCombatGroupStalePointerCrash` | `true` | 7.10.0 | guards Actor::GetCombatGroup against handing back a stale/implausible pointer when read off the main thread during a combat-group reassignment race |
| `bConjurationEnchantAbsorbs` | `true` | ≤ 7.0.20 | fixes a bug where spell absorption triggers on enchanted items using conjuration summons |
| `bConsoleSaveDeadlock` | `true` | 7.4.7 | fixes a deadlock (permanent hang, no crash) when the console 'save' command executes off the main thread, e.g. issued programmatically via Console::ExecuteCommand |
| `bCreateArmorNodeNullPtrCrash` | `true` | ≤ 7.0.20 | fixes typo that may cause a crash somewhere in CreateArmorNode |
| `bCullingFreedObjectCrash` | `true` | 7.4.9 | guards cull traversal against dispatch through a scene object's freed or reused vftable during cell streaming |
| `bDoublePerkApply` | `true` | ≤ 7.0.20 | fixes NPC perks applying twice when you load a game |
| `bDoubleReleaseTripleComPtrTeardown` | `true` | 7.6.4 | (AE-only) fixes a use-after-free crash from a vanilla engine resource wrapper releasing its owned COM pointers twice |
| `bDynamicDOFNullParentCellCrash` | `true` | 7.12.0 | fixes a crash in PlayerCharacter::UpdateDynamicDOF when the player's parent cell is null, e.g. mid cell transition |
| `bEffectShaderDataNullTextureCrash` | `true` | 7.6.0 | fixes a crash when an effect shader has a null base or palette texture assigned |
| `bEquipShoutEventSpam` | `true` | ≤ 7.0.20 | fixes a bug where the "equip shout" procedure will send a "shout equipped" event even if the shout fails to equip |
| `bESLCELLLoadBug` | `true` | ≤ 7.0.20 | fixes issues with interior cells created in ESL files |
| `bFaceGenMorphDataHeadNullPtrCrash` | `true` | ≤ 7.0.20 | fixes a crash in face morphing, possibly related to decapitations |
| `bForgottenShadowLight` | `true` | 7.22.0 | fixes shadow lights staying in the scene, lit and casting, after the object or spell they belong to is gone |
| `bGCArrayCleanupBug` | `true` | 7.7.0 | fixes the Papyrus VM's incremental garbage collector sometimes exiting its array/object cleanup loop after a single entry, forgoing the rest of its time budget and causing progressive script lag/hitches |
| `bGetGameSettingNotFoundCrash` | `true` | 7.4.0 | fixes a crash when the "GetGameSetting" (getgs) console command is given a setting name that doesn't exist |
| `bGetKeywordItemCount` | `false` | ≤ 7.0.20 | fixes the condition function "GetKeywordItemCount", which returns broken results sometimes |
| `bGHeapLeakDetectionCrash` | `true` | ≤ 7.0.20 | fixes a crash where scaleform attempts to report a memory leak but the code doesn't exist in Skyrim's build |
| `bGlobalTime` | `true` | ≤ 7.0.20 | fixes game systems that are affected by game time instead of real time, including old slow time camera movement fix |
| `bInitializeHitDataNullPtrCrash` | `true` | ≤ 7.0.20 | fixes a crash on melee hit that unequipped the weapon at the same time |
| `bIsPlayerInRegionParentCellCheck` | `true` | 7.1.0 | (VR-only) fixes a crash in IsPlayerInRegion caused by missing parent-cell null checks that SE added but VR lacks |
| `bJobListRace` | `true` | 7.11.0 | fixes a crash or hang when the sleep/wait update and a job thread use the same job list at once |
| `bKeyboardPollScancodeOOBCrash` | `true` | 7.4.9 | fixes a crash in BSWin32KeyboardDevice::Poll caused by an unbounded array index when DirectInput returns a malformed keyboard scancode |
| `bLandBaseHeight` | `true` | 7.23.0 | fixes land without height data taking the height of a cell unloaded before, which leaves loose pieces of ground above or below the sea |
| `bLightAddedTwice` | `true` | 7.22.0 | fixes a new light being added to the scene twice in one frame, which lights twice as strongly and leaves a shadow light behind |
| `bLightEffectOwnArt` | `true` | 7.22.0 | fixes a Light effect's light, such as Candlelight's, hanging on another effect of the same body after a load |
| `bLightingShaderLandscapeTextureCrash` | `true` | 7.4.9 | (AE-only) fixes a crash in BSLightingShader::SetupMaterial's inlined landscape texture blending caused by binding a null texture pointer without a null check |
| `bLightingShaderNullTextureCrash` | `true` | 7.4.9 | fixes a crash in BSLightingShader::SetupMaterial caused by binding a null texture pointer without a null check |
| `bLipSync` | `true` | ≤ 7.0.20 | fixes a bug causing lip sync to desync |
| `bLoaderExtraDataDeadlock` | `true` | 7.22.0 | fixes a permanent hang when a reference's saved extra data is read back while its body is still loading |
| `bMemoryAccessErrors` | `true` | ≤ 7.0.20 | fixes miscellaneous errors that are obscured by Skyrim's default allocator |
| `bMO5STypo` | `true` | ≤ 7.0.20 | fixes a typo preventing the game from loading MO5S entries in ARMA forms |
| `bMusicOverlap` | `true` | ≤ 7.0.20 | fixes a bug where multiple music tracks are playing at the same time |
| `bNiControllerNoTarget` | `true` | ≤ 7.0.20 | fixes a crash if a malformed nif with a time controller that has no target is loaded, and logs a warning for the malformed nif |
| `bNullProcessCrash` | `true` | ≤ 7.0.20 | fixes a couple cases where the game can crash when checking the equipped weapons of an actor without an AI process |
| `bOrphanedCastingLight` | `true` | 7.22.0 | fixes a casting light left in the scene when its caster's body goes mid-cast |
| `bPathFollowerRaceCrash` | `true` | 7.23.0 | fixes a crash, often on fast travel, when an NPC far away loses its path while it is still walking along it |
| `bPerkFragmentIsRunning` | `true` | ≤ 7.0.20 | fixes a crash if the IsRunning function of a perk fragment is called on a non-actor form |
| `bPrecomputedPaths` | `true` | ≤ 7.0.20 | fixes a crash when NAVI precomputed paths aren't accurate for your load order and logs a warning |
| `bRemovedSpellBook` | `true` | ≤ 7.0.20 | fixes a crash where learning a spell from a book that is later removed in another plugin causes a crash in the inventory |
| `bSaveScreenshots` | `true` | ≤ 7.0.20 | fixes save screenshots being blank under certain configurations |
| `bSavedHavokDataLoadInit` | `true` | ≤ 7.0.20 | fixes motion vectors for objects with saved havok data that differs significantly from their base state |
| `bScaleformDisplayObjectNullGuard` | `true` | 7.23.0 | prevents a crash when Scaleform cannot resolve a display object such as a local map marker label |
| `bSceneGraphDetachFreedCrash` | `true` | 7.4.9 | guards recursive scene-graph detach traversal against freed or reused nodes during cell teardown |
| `bShadowLightCrossThreadFreeCrash` | `true` | 7.9.0 | fixes a crash when a light released on a job thread, e.g. by the console coc command, is freed while the render thread still uses it; frees are deferred to the end of the frame |
| `bShadowSceneNodeNullPtrCrash` | `true` | ≤ 7.0.20 | fixes a crash in shadowscenenode |
| `bSubIndexTriShapeCreateNullCrash` | `true` | 7.6.1 | fixes rare crashes when a mesh/LOD sub-shape is null: an allocation failure under memory pressure, or an out-of-range/freed segment lookup during terrain/water LOD updates |
| `bSkinTintFlagWithoutColor` | `true` | 7.23.0 | fixes a crash from the skin color overwriting memory when a worn mesh has the FaceGen RGB tint flag on a material without a tint color |
| `bSkyUpdateCloudsNullPtrCrash` | `true` | 7.4.0 | fixes a crash in Sky::UpdateClouds when the current cloud object is null (e.g. during weather transitions; surfaced by sky/weather shader mods) |
| `bStuckMouseButtons` | `true` | 7.1.0 | fixes stuck mouse buttons when a new menu opened and the old menu didn't receive MouseUp |
| `bOcclusionNullPortalGraphGuard` | `true` | 7.20.0 | guards the portal graph occlusion shape test against a null portal graph while a cell change is in flight |
| `bSubmitCullResultsNullArrayGuard` | `true` | 7.19.0 | guards BSCullingProcess::SubmitCullResults against a null object array passed while a cell change is in flight |
| `bFootIkCacheLifetime` | `true` | 7.20.0 | fixes a use-after-free in the foot IK raycast cache by reserving capacity up front and refusing growth past it |
| `bTextureLoadCrash` | `true` | ≤ 7.0.20 | fixes a crash in 1.5.97 when a texture load fails (D6DDDA), this behavior is built-in to 1.6.1170; also logs texture load errors |
| `bTriShapeReleaseBufferGuard` | `true` | 7.3.0 | guards BSGraphics::TriShape::Release against an access violation when the geometry's vertex/index buffer was already freed (seen on some PBR/parallax/SMP meshes) |
| `bTorchLandscape` | `true` | ≤ 7.0.20 | fixes a bug where torches sometimes don't light the landscape |
| `bTreeReflections` | `true` | ≤ 7.0.20 | fixes tree LOD reflection alpha |
| `bVerticalLookSensitivity` | `true` | ≤ 7.0.20 | fixes vertical look sensitivity being tied to framerate |
| `bWeaponBlockScaling` | `true` | ≤ 7.0.20 | fixes weapon blocking so it correctly scales off of the blocking actor's weapon |
| `bAbilityConditionBug` | `true` | 7.1.0 | (VR-only) fixes ability conditions being re-evaluated every frame; throttles evaluation per ActiveEffect to the engine's fActiveEffectConditionUpdateInterval |
| `bBuySellStackSpeechGain` | `true` | 7.1.0 | (VR-only) fixes buying/selling a stack of items only granting speech XP for a single item |
| `bCopyBoneTransformNullCrash` | `true` | 7.4.0 | (VR-only) fixes a null-pointer crash when an actor's animation references a bone name absent from its skeleton (modded/mismatched skeleton) |
| `bHavokMaterialLookupGuard` | `true` | 7.4.9 | (VR-only) validates compressed-mesh material lookup results before Skyrim dereferences the material table |
| `bShadowSceneCrash` | `true` | 7.1.0 | (VR-only) fixes a null-pointer crash in shadow scene light processing distinct from the SE/AE shadowscenenode fix |
| `bVRLoadingMenuClearRace` | `true` | 7.21.0 | (VR-only) fixes a loading menu on a job thread (e.g. console coc) clearing menu render targets while the render thread is drawing |
| `bVRShadowCascadeFrustum` | `true` | 7.18.0 | (VR-only) fixes sun shadow cascades leaving out the bottom of the asymmetric HMD view (sunlight showing through walls); fits the cascades to the widened view frustum |
| `bVRSunCasterListRace` | `true` | 7.21.0 | (VR-only) fixes a race when a cell change (e.g. console coc) clears the sun shadow caster lists while shadow jobs are still filling them |
| `bLockpickingMenuInitCrash` | `true` | 7.4.4 | (VR-only) guards the LockpickingMenu against a null-pointer crash when its lock/pick 3D models aren't loaded yet on the first frame |
| `bBSOpenVRHandIndexNullCrash` | `true` | 7.4.7 | (VR-only) guards BSOpenVR::GetTrackedDeviceIndexForHand against a null-pointer crash when the VR hand-device API is queried while the HMD is asleep / OpenVR is not initialized (no SteamVR null driver loaded) |
| `bMessageBoxMainMenu` | `true` | 7.13.0 | (VR-only) fixes MessageBox dialogs and the Console not being drawn on the main-menu VR UI quad; preserves modal and input order |
| `bMessageBoxMainMenuTest` | `false` | 7.13.0 | (VR-only) shows one main-menu MessageBox per launch for testing; independent of bMessageBoxMainMenu |
| `bMistMenuVRAvatarNodeNullCrash` | `true` | 7.6.3 | (VR-only) guards MistMenu's per-frame HMD/hand avatar-node transform update against a null-pointer crash when a cached node pointer isn't populated |
| `bMapMenuCloseHandlersNullGuard` | `true` | 7.8.0 | (VR-only) guards MapMenu::CloseHandlers' 5-slot input-handler teardown loop against a null or torn/not-yet-constructed handler pointer |
| `bTangentSpaceSignedIndexCrash` | `true` | 7.16.0 | fixes the tangent-space builder corrupting memory above 32768 vertices and hanging above 65535 vertices |
| `bRemovedLightSurfaceLists` | `true` | 7.17.0 | fixes a light the scene removed still lighting the floors and walls it touched while something else holds it |
| `bRenderTargetResizeLeak` | `true` | 7.23.0 | fixes video memory leaking each time the game window is minimized, restored or resized |
| `bNavMeshObstacleNullGuard` | `true` | 7.16.0 | guards the navmesh obstacle processor against a null-pointer crash when a neighbouring navmesh could not be loaded |
| `bNavMeshObstacleStaleRef` | `true` | 7.23.0 | fixes a crash when a queued navmesh obstacle or door reference is no longer valid |
| `bLoadFormDataStaleFormCrash` | `true` | 7.14.0 | fixes a crash when a queued load entry caches a form pointer that is freed before use |
| `bPackageDataTargetTypeMismatchCrash` | `true` | 7.14.0 | fixes a crash when a package procedure reads a non-target package data input as a target |

## [Patches]

| Setting | Default | Since | Description |
| --- | --- | --- | --- |
| `bDisableChargenPrecache` | `false` | ≤ 7.0.20 | disables pre-caching of chargen, unnecessary with RaceMenu installed |
| `bDisableSnowFlag` | `false` | ≤ 7.0.20 | forcably removes snow flags from loaded LTEX, MATO, and STAT forms |
| `bEnableAchievementsWithMods` | `true` | ≤ 7.0.20 | enables achievements with mods active |
| `bFormCaching` | `true` | ≤ 7.0.20 | attempts to speedup form lookups |
| `bINISettingCollection` | `true` | ≤ 7.0.20 | slightly speeds up startup time for lists with a large number of plugins |
| `bMaxStdIO` | `true` | ≤ 7.0.20 | sets the maximum number of open file handles to the maximum available on your system (8192 in most cases, 2048 for older versions of windows) |
| `bRegularQuicksaves` | `false` | ≤ 7.0.20 | makes quicksaves into regular saves |
| `bSafeExit` | `true` | ≤ 7.0.20 | prevent the game from hanging when shutting down |
| `bSaveAddedSoundCategories` | `true` | ≤ 7.0.20 | save the volume of sound categories added by mods |
| `iSaveGameMaxSize` | `128` | ≤ 7.0.20 | expands the maximum uncompressed size of a save game from 64 MB to a configurable size (MB), game default = 64 MB, only go as high as you need! |
| `bScrollingDoesntSwitchPOV` | `false` | ≤ 7.0.20 | disables swapping between 1st/3rd person when using mousewheel scroll to zoom |
| `fSleepWaitTimeModifier` | `1.0f` | ≤ 7.0.20 | modifies your sleep/wait time, 1.0 = default, smaller = faster, larger = slower |
| `bTreeLodReferenceCaching` | `true` | ≤ 7.0.20 | requires form caching to be enabled. speeds up a tree LOD function that slows down proportionate to the number of plugins loaded |
| `bWaterflowAnimation` | `true` | ≤ 7.0.20 | decouple waterflow speed from in-game timescale |
| `fWaterflowSpeed` | `20.0f` | ≤ 7.0.20 | 20.0 = default, smaller = slower, larger = faster |

## [MemoryManager]

| Setting | Default | Since | Description |
| --- | --- | --- | --- |
| `bOverrideMemoryManager` | `true` | ≤ 7.0.20 | overrides Skyrim's memory manager and scrap heap with direct malloc/free calls (both always enabled together) |
| `bOverrideScaleformAllocator` | `true` | ≤ 7.0.20 | overrides Skyrim's scaleform allocator with calls to the global memory manager |
| `bOverrideRenderPassCache` | `true` | ≤ 7.0.20 | overrides Skyrim's render pass cache with direct malloc/free calls |
| `bOverrideHavokMemorySystem` | `true` | ≤ 7.0.20 | overrides Havok's memory manager with direct malloc/free calls |
| `bReplaceImports` | `true` | ≤ 7.0.20 | replace imported CRT memory functions with selected allocator |

## [Warnings]

| Setting | Default | Since | Description |
| --- | --- | --- | --- |
| `bTextureLoadFailed` | `true` | ≤ 7.0.20 | On exit, pops up a message box telling you one or more textures failed to load and have been logged |
| `bPrecomputedPathHasErrors` | `false` | ≤ 7.0.20 | On exit, pops up a message box telling you a precomputed path had an error |
| `bRefHandleLimit` | `true` | ≤ 7.0.20 | Warns when you are close to the reference handle limit at main menu and after loading a save |
| `uRefrMainMenuLimit` | `800000` | ≤ 7.0.20 | Handle count to warn at on main menu |
| `uRefrLoadedGameLimit` | `1000000` | ≤ 7.0.20 | Handle count to warn at after loading a save game |
| `bDupeAddonNodes` | `true` | 7.1.0 | Warns when duplicate ADDN (Addon Node) form indices are found in your load order; pops up a message box and logs to the Engine Fixes log |

## [Debug]

| Setting | Default | Since | Description |
| --- | --- | --- | --- |
| `bPrintDetailedPrecomputedPathInfo` | `false` | ≤ 7.0.20 | disables the precomputed path crash fix and prints detailed information about broken paths |
| `bDisableTBB` | `false` | ≤ 7.0.20 | use CRT allocator instead of tbb - this can and will cause crashes with broken plugins |

## Settings by release

- **7.23.0**: `bLandBaseHeight`, `bPathFollowerRaceCrash`, `bScaleformDisplayObjectNullGuard`, `bSkinTintFlagWithoutColor`, `bRenderTargetResizeLeak`, `bNavMeshObstacleStaleRef`
- **7.22.0**: `bForgottenShadowLight`, `bLightAddedTwice`, `bLightEffectOwnArt`, `bLoaderExtraDataDeadlock`, `bOrphanedCastingLight`
- **7.21.0**: `bVRLoadingMenuClearRace`, `bVRSunCasterListRace`
- **7.20.0**: `bOcclusionNullPortalGraphGuard`, `bFootIkCacheLifetime`
- **7.19.0**: `bSubmitCullResultsNullArrayGuard`
- **7.18.0**: `bVRShadowCascadeFrustum`
- **7.17.0**: `bRemovedLightSurfaceLists`
- **7.16.0**: `bTangentSpaceSignedIndexCrash`, `bNavMeshObstacleNullGuard`
- **7.15.0**: `bAlphaDistanceSort`
- **7.14.0**: `bAlphaPassListDuplicatePush`, `bLoadFormDataStaleFormCrash`, `bPackageDataTargetTypeMismatchCrash`
- **7.13.0**: `bAlphaGroupOrderedNodeNullCrash`, `bMessageBoxMainMenu`, `bMessageBoxMainMenuTest`
- **7.12.0**: `bDynamicDOFNullParentCellCrash`
- **7.11.0**: `bJobListRace`
- **7.10.0**: `bCombatGroupStalePointerCrash`
- **7.9.0**: `bBatchRendererAlphaGeometryGroupOverflow`, `iBatchRendererAlphaGeometryGroupLimit`, `bCullingProcessAppendVirtualPoolGuard`, `bShadowLightCrossThreadFreeCrash`
- **7.8.0**: `bMapMenuCloseHandlersNullGuard`
- **7.7.0**: `bGCArrayCleanupBug`
- **7.6.4**: `bDoubleReleaseTripleComPtrTeardown`
- **7.6.3**: `bBatchRendererShaderTechniqueUAF`, `bMistMenuVRAvatarNodeNullCrash`
- **7.6.1**: `bSubIndexTriShapeCreateNullCrash`
- **7.6.0**: `bEffectShaderDataNullTextureCrash`
- **7.4.9**: `bAcousticSpaceListenerNullRigidBodyCrash`, `bActorValueStorageClearRaceCrash`, `bBatchRendererRenderPassArrayUAF`, `bCullingFreedObjectCrash`, `bKeyboardPollScancodeOOBCrash`, `bLightingShaderLandscapeTextureCrash`, `bLightingShaderNullTextureCrash`, `bSceneGraphDetachFreedCrash`, `bHavokMaterialLookupGuard`
- **7.4.7**: `bConsoleSaveDeadlock`, `bBSOpenVRHandIndexNullCrash`
- **7.4.4**: `bLockpickingMenuInitCrash`
- **7.4.0**: `bGetGameSettingNotFoundCrash`, `bSkyUpdateCloudsNullPtrCrash`, `bCopyBoneTransformNullCrash`
- **7.3.0**: `bTriShapeReleaseBufferGuard`
- **7.2.0**: `bBSTaskPoolNullVtableCrash`
- **7.1.0**: `bIsPlayerInRegionParentCellCheck`, `bStuckMouseButtons`, `bAbilityConditionBug`, `bBuySellStackSpeechGain`, `bShadowSceneCrash`, `bDupeAddonNodes`
- **≤ 7.0.20**: `bVerboseLogging`, `bCleanSKSECoSaves`, `bArcheryDownwardAiming`, `bAnimationLoadSignedCrash`, `bBethesdaNetCrash`, `bBGSKeywordFormLoadCrash`, `bBSLightingAmbientSpecular`, `bBSLightingShaderForceAlphaTest`, `bBSLightingShaderParallaxBug`, `bBSLightingShaderPropertyShadowMap`, `bBSTempEffectNiRTTI`, `bCalendarSkipping`, `bCellInit`, `bClimateLoad`, `bConjurationEnchantAbsorbs`, `bCreateArmorNodeNullPtrCrash`, `bDoublePerkApply`, `bEquipShoutEventSpam`, `bESLCELLLoadBug`, `bFaceGenMorphDataHeadNullPtrCrash`, `bGetKeywordItemCount`, `bGHeapLeakDetectionCrash`, `bGlobalTime`, `bInitializeHitDataNullPtrCrash`, `bLipSync`, `bMemoryAccessErrors`, `bMO5STypo`, `bMusicOverlap`, `bNiControllerNoTarget`, `bNullProcessCrash`, `bPerkFragmentIsRunning`, `bPrecomputedPaths`, `bRemovedSpellBook`, `bSaveScreenshots`, `bSavedHavokDataLoadInit`, `bShadowSceneNodeNullPtrCrash`, `bTextureLoadCrash`, `bTorchLandscape`, `bTreeReflections`, `bVerticalLookSensitivity`, `bWeaponBlockScaling`, `bDisableChargenPrecache`, `bDisableSnowFlag`, `bEnableAchievementsWithMods`, `bFormCaching`, `bINISettingCollection`, `bMaxStdIO`, `bRegularQuicksaves`, `bSafeExit`, `bSaveAddedSoundCategories`, `iSaveGameMaxSize`, `bScrollingDoesntSwitchPOV`, `fSleepWaitTimeModifier`, `bTreeLodReferenceCaching`, `bWaterflowAnimation`, `fWaterflowSpeed`, `bOverrideMemoryManager`, `bOverrideScaleformAllocator`, `bOverrideRenderPassCache`, `bOverrideHavokMemorySystem`, `bReplaceImports`, `bTextureLoadFailed`, `bPrecomputedPathHasErrors`, `bRefHandleLimit`, `uRefrMainMenuLimit`, `uRefrLoadedGameLimit`, `bPrintDetailedPrecomputedPathInfo`, `bDisableTBB`
