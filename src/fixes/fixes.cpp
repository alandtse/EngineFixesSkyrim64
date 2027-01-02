#include "fixes.h"

#include "ability_condition_bug.h"
#include "acoustic_space_listener_null_rigidbody_crash.h"
#include "actorvaluestorage_clear_race_crash.h"
#include "alpha_distance_sort.h"
#include "alpha_group_ordered_node_null_crash.h"
#include "alpha_pass_list_duplicate_push.h"
#include "animation_load_signed_crash.h"
#include "archery_downward_aiming.h"
#include "batchrenderer_alphageometrygroup_overflow.h"
#include "batchrenderer_renderpass_array_uaf.h"
#include "batchrenderer_shader_technique_uaf.h"
#include "bethesda_net_crash.h"
#include "bgskeywordform_load_crash.h"
#include "bslightingambientspecular.h"
#include "bslightingshader_force_alpha_test.h"
#include "bslightingshaderproperty_shadowmap.h"
#include "bsopenvr_hand_index_null_crash.h"
#include "bstaskpool_null_vtable.h"
#include "bstempeffect_nirtti.h"
#include "buy_sell_stack_speech_gain.h"
#include "calendar_skipping.h"
#include "cell_init.h"
#include "climate_load.h"
#include "combatgroup_stale_pointer_crash.h"
#include "conjuration_enchant_absorbs.h"
#include "console_save_deadlock.h"
#include "copybonetransform_null_crash.h"
#include "create_armor_node_nullptr_crash.h"
#include "culling_freed_object_crash.h"
#include "culling_process_append_virtual_pool_guard.h"
#include "double_perk_apply.h"
#include "double_release_triple_comptr_teardown.h"
#include "dynamic_dof_null_parent_cell_crash.h"
#include "effectshaderdata_null_texture_crash.h"
#include "equip_shout_event_spam.h"
#include "esl_cell_loading_bug.h"
#include "facegen_morphdatahead_nullptr_crash.h"
#include "foot_ik_cache_lifetime.h"
#include "forgotten_shadow_light.h"
#include "gc_array_cleanup_bug.h"
#include "get_keyword_item_count.h"
#include "getgamesetting_not_found_crash.h"
#include "gheap_leak_detection_crash.h"
#include "global_time.h"
#include "havok_material_lookup_guard.h"
#include "initialize_hit_data_nullptr_crash.h"
#include "is_player_in_region_parent_cell_check.h"
#include "joblist_race.h"
#include "keyboard_poll_scancode_oob_crash.h"
#include "land_base_height.h"
#include "light_added_twice.h"
#include "light_effect_own_art.h"
#include "lighting_shader_landscape_texture_crash.h"
#include "lighting_shader_null_texture_crash.h"
#include "lip_sync.h"
#include "loader_extra_data_deadlock.h"
#include "loadformdata_stale_form_crash.h"
#include "lockpicking_menu_init_crash.h"
#include "mapmenu_closehandlers_null_guard.h"
#include "memory_access_errors.h"
#include "messagebox_mainmenu.h"
#include "mistmenu_vr_avatar_node_null_crash.h"
#include "mo5s_typo.h"
#include "music_overlap.h"
#include "navmesh_obstacle_null_guard.h"
#include "navmesh_obstacle_stale_ref.h"
#include "nitimecontroller_no_target.h"
#include "null_process_crash.h"
#include "occlusion_null_portal_graph_guard.h"
#include "orphaned_casting_light.h"
#include "packagedata_target_type_mismatch_crash.h"
#include "path_follower_race_crash.h"
#include "perk_fragment_is_running.h"
#include "precomputed_paths.h"
#include "record_type_lookup_race.h"
#include "removed_light_surface_lists.h"
#include "removed_spellbook.h"
#include "render_target_resize_leak.h"
#include "saved_havok_data_load_init.h"
#include "scaleform_display_object_null_guard.h"
#include "scene_graph_detach_freed_crash.h"
#include "shadow_light_cross_thread_free.h"
#include "shadow_scene_crash.h"
#include "shadowscenenode_nullptr_crash.h"
#include "skin_tint_flag_without_color.h"
#include "sky_update_clouds_nullptr_crash.h"
#include "stuck_mouse_buttons.h"
#include "subindextrishape_create_null_crash.h"
#include "submit_cull_results_null_array_guard.h"
#include "tangent_space_signed_index_crash.h"
#include "texture_load_crash.h"
#include "torch_landscape.h"
#include "trishape_release_buffer_guard.h"
#include "vertical_look_sensitivity.h"
#include "vr_loading_menu_clear_race.h"
#include "vr_shadow_cascade_frustum.h"
#include "vr_sun_caster_list_race.h"
#include "weapon_block_scaling.h"

namespace Fixes
{
    void Install()
    {
        if (Settings::Fixes::bAcousticSpaceListenerNullRigidBodyCrash.GetValue())
            AcousticSpaceListenerNullRigidBodyCrash::Install();

        if (Settings::Fixes::bActorValueStorageClearRaceCrash.GetValue())
            ActorValueStorageClearRaceCrash::Install();

        if (Settings::Fixes::bArcheryDownwardAiming.GetValue())
            ArcheryDownwardAiming::Install();

        if (Settings::Fixes::bAnimationLoadSignedCrash.GetValue())
            AnimationLoadSignedCrash::Install();

        if (Settings::Fixes::bBethesdaNetCrash.GetValue())
            BethesdaNetCrash::Install();

        if (Settings::Fixes::bBGSKeywordFormLoadCrash.GetValue())
            BGSKeywordFormLoadCrash::Install();

        if (Settings::Fixes::bBSLightingAmbientSpecular.GetValue())
            BSLightingAmbientSpecular::Install();

        if (Settings::Fixes::bBSLightingShaderForceAlphaTest.GetValue())
            BSLightingShaderForceAlphaTest::Install();

        if (Settings::Fixes::bBSLightingShaderPropertyShadowMap.GetValue())
            BSLightingShaderPropertyShadowMap::Install();

        if (Settings::Fixes::bBSTaskPoolNullVtableCrash.GetValue())
            BSTaskPoolNullVtableCrash::Install();

        if (Settings::Fixes::bBSTempEffectNiRTTI.GetValue())
            BSTempEffectNiRTTI::Install();

        if (Settings::Fixes::bCalendarSkipping.GetValue())
            CalendarSkipping::Install();

        if (Settings::Fixes::bCellInit.GetValue())
            CellInit::Install();

        if (Settings::Fixes::bClimateLoad.GetValue())
            ClimateLoad::Install();

        if (Settings::Fixes::bCombatGroupStalePointerCrash.GetValue())
            CombatGroupStalePointerCrash::Install();

        if (Settings::Fixes::bConjurationEnchantAbsorbs.GetValue())
            ConjurationEnchantAbsorbs::Install();

        if (Settings::Fixes::bConsoleSaveDeadlock.GetValue())
            ConsoleSaveDeadlock::Install();

        if (Settings::Fixes::bCreateArmorNodeNullPtrCrash.GetValue())
            CreateArmorNodeNullPtrCrash::Install();

        if (Settings::Fixes::bDoublePerkApply.GetValue())
            DoublePerkApply::Install();

        if (Settings::Fixes::bDoubleReleaseTripleComPtrTeardown.GetValue())
            DoubleReleaseTripleComPtrTeardown::Install();

        if (Settings::Fixes::bDynamicDOFNullParentCellCrash.GetValue())
            DynamicDOFNullParentCellCrash::Install();

        if (Settings::Fixes::bEffectShaderDataNullTextureCrash.GetValue())
            EffectShaderDataNullTextureCrash::Install();

        if (Settings::Fixes::bEquipShoutEventSpam.GetValue())
            EquipShoutEventSpam::Install();

        if (Settings::Fixes::bESLCELLLoadBug.GetValue())
            ESLCELLLoadingBugs::Install();

        if (Settings::Fixes::bFaceGenMorphDataHeadNullPtrCrash.GetValue())
            FaceGenMorphDataHeadNullPtrCrash::Install();

        if (Settings::Fixes::bForgottenShadowLight.GetValue())
            ForgottenShadowLight::Install();

        if (Settings::Fixes::bGCArrayCleanupBug.GetValue())
            GCArrayCleanupBug::Install();

        if (Settings::Fixes::bGetGameSettingNotFoundCrash.GetValue())
            GetGameSettingNotFoundCrash::Install();

        if (Settings::Fixes::bGetKeywordItemCount.GetValue())
            GetKeywordItemCount::Install();

        if (Settings::Fixes::bGHeapLeakDetectionCrash.GetValue())
            GHeapLeakDetectionCrash::Install();

        if (Settings::Fixes::bGlobalTime.GetValue())
            GlobalTime::Install();

        if (Settings::Fixes::bInitializeHitDataNullPtrCrash.GetValue())
            InitializeHitDataNullPtrCrash::Install();

        if (Settings::Fixes::bIsPlayerInRegionParentCellCheck.GetValue())
            IsPlayerInRegionParentCellCheck::Install();

        if (Settings::Fixes::bJobListRace.GetValue())
            JobListRace::Install();

        if (Settings::Fixes::bKeyboardPollScancodeOOBCrash.GetValue())
            KeyboardPollScancodeOOBCrash::Install();

        if (Settings::Fixes::bLandBaseHeight.GetValue())
            LandBaseHeight::Install();

        if (Settings::Fixes::bLightAddedTwice.GetValue())
            LightAddedTwice::Install();

        if (Settings::Fixes::bLightEffectOwnArt.GetValue())
            LightEffectOwnArt::Install();

        if (Settings::Fixes::bLightingShaderLandscapeTextureCrash.GetValue())
            LightingShaderLandscapeTextureCrash::Install();

        if (Settings::Fixes::bLightingShaderNullTextureCrash.GetValue())
            LightingShaderNullTextureCrash::Install();

        if (Settings::Fixes::bLipSync.GetValue())
            LipSync::Install();

        if (Settings::Fixes::bLoaderExtraDataDeadlock.GetValue())
            LoaderExtraDataDeadlock::Install();

        if (Settings::Fixes::bMemoryAccessErrors.GetValue())
            MemoryAccessErrors::Install();

        if (Settings::Fixes::bMO5STypo.GetValue())
            MO5STypo::Install();

        if (Settings::Fixes::bMusicOverlap.GetValue())
            MusicOverlap::Install();

        if (Settings::Fixes::bNiControllerNoTarget.GetValue())
            NiTimeControllerNoTarget::Install();

        if (Settings::Fixes::bNullProcessCrash.GetValue())
            NullProcessCrash::Install();

        if (Settings::Fixes::bOrphanedCastingLight.GetValue())
            OrphanedCastingLight::Install();

        if (Settings::Fixes::bPrecomputedPaths.GetValue())
            PrecomputedPaths::Install();

        if (Settings::Fixes::bPathFollowerRaceCrash.GetValue())
            PathFollowerRaceCrash::Install();

        if (Settings::Fixes::bPerkFragmentIsRunning.GetValue())
            PerkFragmentIsRunning::Install();

        if (Settings::Fixes::bRemovedLightSurfaceLists.GetValue())
            RemovedLightSurfaceLists::Install();

        if (Settings::Fixes::bRecordTypeLookupRace.GetValue())
            RecordTypeLookupRace::Install();

        if (Settings::Fixes::bRemovedSpellBook.GetValue())
            RemovedSpellBook::Install();

        if (Settings::Fixes::bSavedHavokDataLoadInit.GetValue())
            SavedHavokDataLoadInit::Install();

        if (Settings::Fixes::bScaleformDisplayObjectNullGuard.GetValue())
            ScaleformDisplayObjectNullGuard::Install();

        if (Settings::Fixes::bShadowSceneNodeNullPtrCrash.GetValue())
            ShadowSceneNodeNullPtrCrash::Install();

        if (Settings::Fixes::bSkinTintFlagWithoutColor.GetValue())
            SkinTintFlagWithoutColor::Install();

        if (Settings::Fixes::bSkyUpdateCloudsNullPtrCrash.GetValue())
            SkyUpdateCloudsNullPtrCrash::Install();

        if (Settings::Fixes::bSubIndexTriShapeCreateNullCrash.GetValue())
            SubIndexTriShapeCreateNullCrash::Install();

        if (Settings::Fixes::bTextureLoadCrash.GetValue())
            TextureLoadCrash::Install();

        if (Settings::Fixes::bTriShapeReleaseBufferGuard.GetValue())
            TriShapeReleaseBufferGuard::Install();

        if (Settings::Fixes::bTorchLandscape.GetValue())
            TorchLandscape::Install();

        if (Settings::Fixes::bVerticalLookSensitivity.GetValue())
            VerticalLookSensitivity::Install();

        if (Settings::Fixes::bWeaponBlockScaling.GetValue())
            WeaponBlockScaling::Install();

        if (Settings::Fixes::bCullingFreedObjectCrash.GetValue())
            CullingFreedObjectCrash::Install();

        if (Settings::Fixes::bSceneGraphDetachFreedCrash.GetValue())
            SceneGraphDetachFreedCrash::Install();

        if (Settings::Fixes::bBatchRendererAlphaGeometryGroupOverflow.GetValue())
            BatchRendererAlphaGeometryGroupOverflow::Install();

        if (Settings::Fixes::bCullingProcessAppendVirtualPoolGuard.GetValue())
            CullingProcessAppendVirtualPoolGuard::Install();

        if (Settings::Fixes::bSubmitCullResultsNullArrayGuard.GetValue())
            SubmitCullResultsNullArrayGuard::Install();

        if (Settings::Fixes::bFootIkCacheLifetime.GetValue())
            FootIkCacheLifetime::Install();
        if (Settings::Fixes::bOcclusionNullPortalGraphGuard.GetValue())
            OcclusionNullPortalGraphGuard::Install();

        if (Settings::Fixes::bAlphaGroupOrderedNodeNullCrash.GetValue())
            AlphaGroupOrderedNodeNullCrash::Install();

        if (Settings::Fixes::bAlphaPassListDuplicatePush.GetValue())
            AlphaPassListDuplicatePush::Install();

        if (Settings::Fixes::bBatchRendererRenderPassArrayUAF.GetValue())
            BatchRendererRenderPassArrayUAF::Install();

        if (Settings::Fixes::bBatchRendererShaderTechniqueUAF.GetValue())
            BatchRendererShaderTechniqueUAF::Install();

        if (Settings::Fixes::bShadowLightCrossThreadFreeCrash.GetValue())
            ShadowLightCrossThreadFree::Install();

        if (Settings::Fixes::bAlphaDistanceSort.GetValue())
            AlphaDistanceSort::Install();

        if (Settings::Fixes::bTangentSpaceSignedIndexCrash.GetValue())
            TangentSpaceSignedIndexCrash::Install();

        if (Settings::Fixes::bNavMeshObstacleNullGuard.GetValue())
            NavMeshObstacleNullGuard::Install();

        if (Settings::Fixes::bNavMeshObstacleStaleRef.GetValue())
            NavMeshObstacleStaleRef::Install();

        if (Settings::Fixes::bRenderTargetResizeLeak.GetValue())
            RenderTargetResizeLeak::Install();

        // VR-only fixes (runtime-gated inside each Install())
        if (Settings::Fixes::bAbilityConditionBug.GetValue())
            AbilityConditionBug::Install();

        if (Settings::Fixes::bBuySellStackSpeechGain.GetValue())
            BuySellStackSpeechGain::Install();

        if (Settings::Fixes::bCopyBoneTransformNullCrash.GetValue())
            CopyBoneTransformNullCrash::Install();

        if (Settings::Fixes::bHavokMaterialLookupGuard.GetValue())
            HavokMaterialLookupGuard::Install();

        if (Settings::Fixes::bBSOpenVRHandIndexNullCrash.GetValue())
            BSOpenVRHandIndexNullCrash::Install();

        if (Settings::Fixes::bMessageBoxMainMenu.GetValue())
            MessageBoxMainMenu::Install();

        if (Settings::Fixes::bMistMenuVRAvatarNodeNullCrash.GetValue())
            MistMenuVRAvatarNodeNullCrash::Install();

        if (Settings::Fixes::bShadowSceneCrash.GetValue())
            ShadowSceneCrash::Install();

        if (Settings::Fixes::bVRLoadingMenuClearRace.GetValue())
            VRLoadingMenuClearRace::Install();

        if (Settings::Fixes::bVRShadowCascadeFrustum.GetValue())
            VRShadowCascadeFrustum::Install();

        if (Settings::Fixes::bVRSunCasterListRace.GetValue())
            VRSunCasterListRace::Install();

        if (Settings::Fixes::bLockpickingMenuInitCrash.GetValue())
            LockpickingMenuInitCrash::Install();

        if (Settings::Fixes::bMapMenuCloseHandlersNullGuard.GetValue())
            MapMenuCloseHandlersNullGuard::Install();

        if (Settings::Fixes::bLoadFormDataStaleFormCrash.GetValue())
            LoadFormDataStaleFormCrash::Install();

        if (Settings::Fixes::bPackageDataTargetTypeMismatchCrash.GetValue())
            PackageDataTargetTypeMismatchCrash::Install();
    }
}
