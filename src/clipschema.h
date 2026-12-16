typedef struct { const char *name,*fields; } ClTable;
static const ClTable cl_tables[]={
  {"sqlite_schema",""},
  {"ExternalTableAndColumnName","tTableName tColumnName"},
  {"RemovedExternal","bExternalID"},
  {"ExternalChunk","bExternalID iOffset"},
  {"Project",
    "p_PW_ID tProjectInternalVersion tProjectName iProjectCanvas iProjectItemBank iProjectCutBank iProjectLayerCompManager "
    "iProjectRootCanvasNode iDefaultPageUnit rDefaultPageWidth rDefaultPageHeight rDefaultPageResolution "
    "iDefaultPageChannelBytes iDefaultPageChannelOrder iDefaultPageColorType iDefaultPageBlackChecked iDefaultPageWhiteChecked "
    "rDefaultPageToneLine iDefaultPageUsePaper iDefaultPagePaperRed iDefaultPagePaperGreen iDefaultPagePaperBlue "
    "iDefaultPageUseTemplate tDefaultPageTemplatePath tDefaultPageTemplatePath2 tDefaultPageTemplateName "
    "iDefaultPageIsUserTemplate iDefaultPageDoublePage tDefaultPagePresetID iDefaultPageCheckBookBinding "
    "bDefaultSrcPageColorProfile bDefaultSimulatePageColorProfile iDefaultPageCelUseTemplate tDefaultPageCelTemplatePath "
    "tDefaultPageCelTemplatePath2 tDefaultPageCelTemplateName tDefaultPageCelTemplateUUID iDefaultPageCelIsUserTemplate "
    "iDefaultPageUseCropFrame tDefaultPageTemplateUUID iDefaultPageUseDefaultCoverInfo tDefaultPageSettingType "
    "iDefaultPageRecordTimeLapse iDefaultPageTimeLapseCodec"},
  {"sqlite_sequence","_name _seq"},
  {"CanvasItemBank","p_PW_ID iMainId iModelBankMainIndex iBankRootItemMainIndex"},
  {"CanvasItem","p_PW_ID"},
  {"Canvas",
    "p_PW_ID iMainId iCanvasUnit rCanvasWidth rCanvasHeight rCanvasResolution iCanvasChannelBytes iCanvasDefaultChannelOrder "
    "iCanvasRootFolder iCanvasCurrentLayer iCanvasDoSimulateColor _CanvasSrcProfileName _CanvasSrcProfile _CanvasDstProfileName "
    "_CanvasDstProfile _CanvasRenderingIntent _CanvasUseLibraryType iCanvasSimulateRenderingIntent iCanvasSimulateUseLibraryType "
    "tCanvasSimulateSrcProfileName bCanvasSimulateSrcProfile tCanvasSimulateDstProfileName bCanvasSimulateDstProfile "
    "iCanvasUseColorAdjustment bCanvasColorAdjustmentToneCurve bCanvasColorAdjustmentLevel iCanvasDefaultColorTypeIndex "
    "iCanvasDefaultColorBlackChecked iCanvasDefaultColorWhiteChecked rCanvasDefaultToneLine iCanvasDoublePage "
    "iCanvasRenderMipmapForceSaved iCanvasWorkTime iCanvas3DModelDataLoaderIndex iTimeLapseCodec"},
  {"CanvasPreview","p_PW_ID iMainId iCanvasId iImageType iImageWidth iImageHeight bImageData"},
  {"Mipmap","p_PW_ID iMainId iCanvasId iLayerId iMipmapCount iBaseMipmapInfo"},
  {"Layer",
    "p_PW_ID iMainId iCanvasId tLayerName iLayerType iLayerLock iLayerClip iLayerMasking iLayerOffsetX iLayerOffsetY "
    "iLayerRenderOffscrOffsetX iLayerRenderOffscrOffsetY iLayerMaskOffsetX iLayerMaskOffsetY iLayerMaskOffscrOffsetX "
    "iLayerMaskOffscrOffsetY iLayerOpacity iLayerComposite iLayerUsePaletteColor iLayerNoticeablePaletteColor iLayerPaletteRed "
    "iLayerPaletteGreen iLayerPaletteBlue iLayerFolder iLayerVisibility iLayerSelect iLayerNextIndex iLayerFirstChildIndex "
    "tLayerUuid iLayerRenderMipmap iLayerLayerMaskMipmap iLayerRenderThumbnail iLayerLayerMaskThumbnail _UsePreviewColorType "
    "_UsePreviewMaskColorType _EffectRangeType _DraftLayer _FilterLayerV132 _FilterLayerColorMixingInfo "
    "_GradationFillColorMixingInfo iDrawColorMainRed iDrawColorMainGreen iDrawColorMainBlue iDrawColorEnable "
    "iDrawToRenderOffscreenType iSpecialRenderType iDrawToRenderMipmapType iMoveOffsetAndExpandType iFixOffsetAndExpandType "
    "iRenderBoundForLayerMoveType iSetRenderThumbnailInfoType iDrawRenderThumbnailType bMonochromeFillInfo iLayerColorTypeIndex "
    "iLayerColorTypeBlackChecked iLayerColorTypeWhiteChecked"},
  {"MipmapInfo","p_PW_ID iMainId iCanvasId iLayerId rThisScale iOffscreen iNextIndex"},
  {"Offscreen","p_PW_ID iMainId iCanvasId iLayerId bAttribute bBlockData"},
  {"LayerThumbnail",
    "p_PW_ID iMainId iCanvasId iLayerId iThumbnailSmallerNeedRefresh iThumbnailSmallNeedRefresh iThumbnailMiddleNeedRefresh "
    "iThumbnailLargeNeedRefresh iThumbnailLargerNeedRefresh iThumbnailMiddle2xNeedRefresh iThumbnailLarger2xNeedRefresh "
    "iThumbnailSmallerNeedRefresh1 iThumbnailSmallNeedRefresh1 iThumbnailMiddleNeedRefresh1 iThumbnailLargeNeedRefresh1 "
    "iThumbnailLargerNeedRefresh1 iThumbnailMiddle2xNeedRefresh1 iThumbnailLarger2xNeedRefresh1 iThumbnailDrewMode "
    "iThumbnailFixMode iThumbnailCanvasWidth iThumbnailCanvasHeight iThumbnailUseDrawColor iThumbnailMainColorRed "
    "iThumbnailMainColorGreen iThumbnailMainColorBlue iThumbnailSubColorRed iThumbnailSubColorGreen iThumbnailSubColorBlue "
    "iThumbnailOffscreen iThumbnailColorTypeIndex iThumbnailColorTypeBlack iThumbnailColorTypeWhite "
    "iThumbnailPrewviewColorTypeIndex iThumbnailPrewviewColorTypeBlack iThumbnailPrewviewColorTypeWhite "
    "iThumbnailPrewviewColorTypeOpacity iThumbnailPrewviewColorTypeImage iThumbnailPrewviewColorTypeAlpha "
    "iThumbnailPrewviewMaskBinarize iThumbnailPrewviewMaskThreshold iThumbnailDrewUseCanvasAspect0 "
    "iThumbnailDrewUseCanvasAspect1"},
  {"AnimationCutBank","p_PW_ID iMainId iFirstTimeLine iFirstScenario iCurrentIndex iEnable _FlagScenarioV155"},
  {"LayerCompManager","p_PW_ID iMainId iFirstLayerCompIndex iLastStateLayerCompIndex iAppliedLayerCompIndex"},
  {"LayerComp","p_PW_ID iMainId iBankId iCompNextIndex tCompName bCompUuid bCompLayerInfo"},
  {"ElemScheme","p_PW_ID tTableName iElemType iMaxIndex"},
  {"ParamScheme",
    "p_PW_ID tTableName tLabelName iDataType iFlag iOwnerType iLockType iLockSpecified _AlternativeLockType "
    "_AlternativeLockSpecified tLinkTable"},
};
static const int cl_attr[][6]={
  {1,0,0,0,0,0},{2,0,0,0,0,0},{1,0,0,1,0,0},{3,0,0,0,0,0},{1,4,0,1,0,0},
  {2,0,0,1,0,0},{4,0,0,0,0,0},{4,0,0,1,0,0},{1,0,2,2,0,0},{1,0,4,2,0,0},
  {1,6,0,1,0,0},{3,0,0,1,0,0},{1,0,0,4,2,1},{1,0,1024,2,0,0},{1,0,8,2,0,0},
  {1,0,0,4,2,0},{1,0,2048,2,0,0},{1,4,0,0,0,0},{1,6,0,4,1024,0},{1,6,0,0,0,0},
  {1,4,0,4,1024,0},{1,6,0,4,2,0},{3,0,0,2,0,0},{1,6,0,4,4,0},{1,0,4096,2,0,0},
  {1,0,0,4,1,0},{1,2,0,0,0,0},{3,0,0,4,2,1},{1,6,0,4,2048,0},
};
static const struct { const char *table; int type; const char *columns; } cl_specs[]={
  {"Offscreen",0,"ICanvasId JLayerId HAttribute HBlockData"},
  {"VOffscreen",0,
    "ICanvasId JLayerId CVOffscreenWidth CVOffscreenHeight CVOffscreenHorizontalBlockCount CVOffscreenVerticalBlockCount "
    "CVOffscreenBlockBinarySize HVOffscreenBlockBinary CBlockDataChannelOrder CBlockDataChannelBytes "
    "CBlockDataChannelImageCount CBlockDataPixelBytes CBlockDataOffsetImageBlockBytes CBlockDataOffsetImagePixelBytes "
    "CBlockDataOffsetImageRowBytes CBlockDataOffsetAlphaPixelBytes CBlockDataOffsetAlphaRowBytes CBlockDataOffsetImageBlock "
    "CBlockDataHorizontalBlockWide CBlockDataVerticalBlockWide CBlockDataHorizontalBlockShift CBlockDataVerticalBlockShift "
    "CInitColorDataDoInitialize CInitColorDataAlphaValue CInitColorDataImageValueCount CInitColorDataImageValue00 "
    "CInitColorDataImageValue01 CInitColorDataImageValue02 CInitColorDataImageValue03 CInitColorDataImageValue04 "
    "CInitColorDataImageValue05 CInitColorDataImageValue06 CInitColorDataImageValue07 CInitColorDataImageValue08 "
    "CInitColorDataImageValue09"},
  {"MipmapInfo",0,"ICanvasId JLayerId FThisScale EOffscreen:Offscreen KNextIndex"},
  {"Mipmap",0,"ICanvasId JLayerId CMipmapCount EBaseMipmapInfo:MipmapInfo"},
  {"LayerThumbnail",0,
    "ICanvasId JLayerId AThumbnailSmallerNeedRefresh CThumbnailSmallNeedRefresh CThumbnailMiddleNeedRefresh "
    "CThumbnailLargeNeedRefresh AThumbnailLargerNeedRefresh AThumbnailMiddle2xNeedRefresh AThumbnailLarger2xNeedRefresh "
    "AThumbnailSmallerNeedRefresh1 AThumbnailSmallNeedRefresh1 AThumbnailMiddleNeedRefresh1 AThumbnailLargeNeedRefresh1 "
    "AThumbnailLargerNeedRefresh1 AThumbnailMiddle2xNeedRefresh1 AThumbnailLarger2xNeedRefresh1 CThumbnailDrewMode "
    "CThumbnailFixMode CThumbnailCanvasWidth CThumbnailCanvasHeight CThumbnailUseDrawColor CThumbnailMainColorRed "
    "CThumbnailMainColorGreen CThumbnailMainColorBlue CThumbnailSubColorRed CThumbnailSubColorGreen CThumbnailSubColorBlue "
    "AThumbnailColorTypeIndex AThumbnailColorTypeBlack AThumbnailColorTypeWhite AThumbnailPrewviewColorTypeIndex "
    "AThumbnailPrewviewColorTypeBlack AThumbnailPrewviewColorTypeWhite AThumbnailPrewviewColorTypeOpacity "
    "AThumbnailPrewviewColorTypeImage AThumbnailPrewviewColorTypeAlpha AThumbnailPrewviewColorTypeMask "
    "AThumbnailPrewviewMaskBinarize AThumbnailPrewviewMaskThreshold AThumbnailDrewUseCanvasAspect0 "
    "AThumbnailDrewUseCanvasAspect1 EThumbnailOffscreen:Offscreen"},
  {"Layer",4,
    "ICanvasId DLayerName CLayerType CLayerLock CLayerClip CLayerMasking CLayerOffsetX CLayerOffsetY CLayerRenderOffscrOffsetX "
    "CLayerRenderOffscrOffsetY CLayerMaskOffsetX CLayerMaskOffsetY CLayerMaskOffscrOffsetX CLayerMaskOffscrOffsetY "
    "ALayerOpacity ALayerComposite ALayerUsePaletteColor ALayerNoticeablePaletteColor ALayerPaletteRed ALayerPaletteGreen "
    "ALayerPaletteBlue CLayerFolder ALayerVisibility ALayerSelect DLayerUuid VLayerNextIndex VLayerFirstChildIndex "
    "ELayerRenderMipmap:Mipmap ELayerLayerMaskMipmap:Mipmap ELayerRenderThumbnail:LayerThumbnail "
    "ELayerLayerMaskThumbnail:LayerThumbnail ADrawColorMainRed ADrawColorMainGreen ADrawColorMainBlue ADrawColorSubRed "
    "ADrawColorSubGreen ADrawColorSubBlue ADrawColorEnable AReferLayer ADraftLayer AMaterialContentType ALayerColorTypeIndex "
    "ALayerColorTypeBlackChecked ALayerColorTypeWhiteChecked APreviewColorTypeIndex APreviewColorTypeBlackChecked "
    "APreviewColorTypeWhiteChecked APreviewColorTypeColorToAlpha APreviewColorTypeApplyOpacity "
    "APreviewColorTypeApplyOpacityNewRender APreviewColorTypeThresholdImage APreviewColorTypeThresholdAlpha "
    "AUsePreviewColorType APreviewMaskBinarize APreviewMaskThreshold AUsePreviewMaskColorType AEffectRangeType "
    "CDrawToRenderOffscreenType CDrawToMaskOffscreenType CSpecialRenderType CDrawToRenderMipmapType CDrawToMaskMipmapType "
    "CEffectLayerRenderType CEffectRenderType CEffectReferAreaType CEffectSetUpdateRectType CEffectOffscreenFixType "
    "CEffectOffscreenMoveType CMoveOffsetAndExpandType CFixOffsetAndExpandType CRenderBoundForLayerMoveType "
    "CMaskBoundForLayerMoveType CSetRenderThumbnailInfoType CSetMaskThumbnailInfoType CDrawRenderThumbnailType "
    "AShowImageAreaColorRed AShowImageAreaColorGreen AShowImageAreaColorBlue LBankItemUuid EFirstLayerObject:LayerObject "
    "AEnableSelectLayerObject DCurrentLayerObjectUUID CTextLayerType HTextLayerString HTextLayerAttributes "
    "HTextLayerStringArray HTextLayerAttributesArray GTextLayerAddAttributesV01 ATextLayerAttributesVersion CTextLayerVersion "
    "ATextLayerNameAutoChangeEnabled CVectorNormalType EVectorNormalStrokeIndex:VectorObjectList "
    "EVectorNormalFillIndex:VectorObjectList EVectorNormalBalloonIndex:VectorObjectList HVectorNormalStroke HVectorNormalFill "
    "HVectorNormalBalloon AMixSubColorForEveryPlot HResizableImageInfo EResizableOriginalMipmap:Mipmap CResizableLockFlag "
    "AResizableBlackIndex DLinkLayerUUID DLinkLayerItemUUID ALinkLayerLastUpdate BLinkLayerTime BLinkLayerTimeForTimeLine "
    "DLinkLayerTimeLine ALinkLayerLastModifiedCount GLinkLayerInfo ALinkLayerStatus GLinkLayerRenderSettings "
    "bLinkLayerLayerComp EComicFrameLineMipmap:Mipmap AComicFrameColorTypeIndex AComicFrameColorTypeBlackChecked "
    "AComicFrameColorTypeWhiteChecked AComicFramePreviewColorTypeIndex AComicFramePreviewColorTypeBlackChecked "
    "AComicFramePreviewColorTypeWhiteChecked AComicFramePreviewColorTypeColorToAlpha AComicFramePreviewColorTypeApplyOpacity "
    "AComicFramePreviewColorTypeThresholdImage AComicFramePreviewColorTypeThresholdAlpha "
    "AComicFramePreviewColorTypeThresholdMask AComicFrameUsePreviewColorType EManager3D:Manager3D EManager3DOd:Manager3DOd "
    "PFlag3DOdRelease PHasNewDessindoll PHasPrimitive PHas1_0_6 PHas1_0_7 MHas1_0_8 MHas1_0_9 MHas1_0_10 MHas1_0_11 MHas1_0_12 "
    "MHas1_0_13 MHas1_0_14 MHas1_0_15 MHas1_0_16 MHas1_0_17 MHas1_0_18 ERulerVectorIndex:VectorObjectList "
    "ESpecialRulerManager:SpecialRulerManager ARulerRange AGuideMove GFilterLayerInfo PFilterLayerV132 "
    "PFilterLayerColorMixingInfo HGradationFillInfo MGradationFillColorMixingInfo HMonochromeFillInfo HLayerEffectInfo "
    "ALayerEffectEdgeNewRender GCropFrame CComicStoryInfoType AComicStoryInfoForRightPage EStreamLineIndex:StreamLine "
    "CAudioLayer EVoiceSpeakParam:SpeechSynthesis CWebCooperationLayerEditable ALightTableReferCell AAnimationFolder "
    "DAnimationCelCurrentUuid HAnimationCaptionAttribute AAnimationCaptionUseAttributeType ETimeLineOriginalMipmap:Mipmap "
    "ETimeLineOriginalMaskMipmap:Mipmap CTimeLineLayerKeyFrameEnabled CTimeLineTransformedByAction ATimeLineRenderOriginalLeft "
    "ATimeLineRenderOriginalTop ATimeLineRenderOriginalRight ATimeLineRenderOriginalBottom ATimeLineMaskOriginalLeft "
    "ATimeLineMaskOriginalTop ATimeLineMaskOriginalRight ATimeLineMaskOriginalBottom ATimeLineRenderOriginalOffsetX "
    "ATimeLineRenderOriginalOffsetY ATimeLineMaskOriginalOffsetX ATimeLineMaskOriginalOffsetY ATimeLineRenderExtentLeft "
    "ATimeLineRenderExtentTop ATimeLineRenderExtentRight ATimeLineRenderExtentBottom ATimeLineMaskExtentLeft "
    "ATimeLineMaskExtentTop ATimeLineMaskExtentRight ATimeLineMaskExtentBottom ATimeLineOriginalLayerOpacity "
    "ATimeLineRenderFixAspectRatio ATimeLineMaskFixAspectRatio HCamera2DResizableImageInfo BCamera2DOriginalFrameCenterX "
    "BCamera2DOriginalFrameCenterY ACamera2DApplyTransform GLightTableInfo"},
  {"LayerObject",8,
    "ICanvasId JLayerId DObjectUuid DBankItemUuid DObjectName AObjectLock AObjectVisibility AObjectSelect AObjectPickmask "
    "XObjectNext ECamera:CameraInfo ECameraNode3D:CameraNodeInfo ECharacter:CharacterInfo HDessindoll ERoom:RoomInfo "
    "ESmallObject:SmallObjectInfo HPrimitive3D ELight:LightInfo EFolder:FolderInfo CIsAudio"},
  {"CameraInfo",0,
    "ICanvasId JLayerId OLayerObjectId BCameraPositionX BCameraPositionY BCameraPositionZ BCameraTargetX BCameraTargetY "
    "BCameraTargetZ BCameraUpX BCameraUpY BCameraUpZ BCameraTwist BFrustumLeft BFrustumRight BFrustumTop BFrustumBottom "
    "BFrustumNear BFrustumFar AFrustumOrtho BFrustumTempLeft BFrustumTempRight BFrustumTempTop BFrustumTempBottom "
    "BFrustumTempNear BFrustumTempFar AFrustumTempOrtho AViewportXmin AViewportYmin AViewportWidth AViewportHeight "
    "BLayerOpticalAxisPtX BLayerOpticalAxisPtY DCameraUuidMain DCameraUuidSub0 DCameraUuidSub1 DCameraUuidSub2 DCameraUuidSub3 "
    "DCameraUuidSub4"},
  {"CameraNodeInfo",0,"ICanvasId JLayerId OLayerObjectId DCameraNodeUUID"},
  {"CharacterInfo",0,
    "ICanvasId JLayerId OLayerObjectId DCharacterUUID ACharacterGUIOpened ACanvasItemSourceIsMadeByCanvasItemMaker "
    "DCanvasItemSourceFileName ACanvasItemSourceMaterialOwnerUserId ACanvasItemSourceMaterialAssetsContentId "
    "DCanvasItemSourceMaterialRevision ACanvasItemSourceMaterialIsUploadable APoseMotionIsMadeByMaterialOwner "
    "DPoseMotionSourceFileName APoseMotionSourceMaterialOwnerUserId APoseMotionSourceMaterialAssetsContentId "
    "DPoseMotionSourceMaterialRevision APoseMotionSourceMaterialIsUploadable"},
  {"DessinDollInfo",0,"ICanvasId JLayerId OLayerObjectId DDessindollUUID ADessindollGUIOpened"},
  {"RoomInfo",0,
    "ICanvasId JLayerId OLayerObjectId DRoomObjectUUID ACanvasItemSourceIsMadeByCanvasItemMaker DCanvasItemSourceFileName "
    "ACanvasItemSourceMaterialOwnerUserId ACanvasItemSourceMaterialAssetsContentId DCanvasItemSourceMaterialRevision "
    "ACanvasItemSourceMaterialIsUploadable"},
  {"SmallObjectInfo",0,
    "ICanvasId JLayerId OLayerObjectId DSmallObjectUUID GSmallObjectTreeNodeGUIOpenClose GSmallObjectTreeNodeGUIName "
    "ACanvasItemSourceIsMadeByCanvasItemMaker DCanvasItemSourceFileName ACanvasItemSourceMaterialOwnerUserId "
    "ACanvasItemSourceMaterialAssetsContentId DCanvasItemSourceMaterialRevision ACanvasItemSourceMaterialIsUploadable"},
  {"PrimitiveInfo",0,
    "ICanvasId JLayerId OLayerObjectId DPrimitiveUUID GDiffuseTextureExternalFilePath GNormalTextureExternalFilePath "
    "APrimitiveGUIOpened ADiffuseBaseTextureImageValid"},
  {"LightInfo",0,"ICanvasId JLayerId OLayerObjectId ALightIndex DLightUuid ALightType"},
  {"FolderInfo",0,"ICanvasId JLayerId OLayerObjectId DFolderObjectUUID AFolderChildCount AFolderGUIOpened"},
  {"VectorObjectList",0,"ICanvasId JLayerId HVectorData"},
  {"Manager3D",0,
    "ICanvasId JLayerId BCameraPositionX BCameraPositionY BCameraPositionZ BCameraTargetX BCameraTargetY BCameraTargetZ "
    "BCameraUpX BCameraUpY BCameraUpZ BFrustumLeft BFrustumRight BFrustumTop BFrustumBottom BFrustumNear BFrustumFar "
    "BFrustumTempLeft BFrustumTempRight BFrustumTempTop BFrustumTempBottom BFrustumTempNear BFrustumTempFar AViewportWidth "
    "AViewportHeight BCanvasRectLeft BCanvasRectTop BCanvasRectRight BCanvasRectBottom BCameraPers BCameraRoll AIsDispGrid "
    "AIsLighting AIsUseManipulator AIsAngleLimit AIsDrawShadow CModelInfoCount EModelInfoFirstIndex:ModelInfo3D "
    "BLayerFrustumAxisPtX BLayerFrustumAxisPtY BCameraPersFloat BCameraRollFloat BLight0VectorX BLight0VectorY BLight0VectorZ "
    "BLight0VectorW"},
  {"ModelInfo3D",0,
    "ICanvasId JLayerId CModelNo CModelType HModelRootNodeTranslation HModelSkeletonRootNodeTranslation HModelNodeRotation "
    "HModelNodeInfo HBBox CScale FOffsetScale FOutlineWidth COutlineColorR COutlineColorG COutlineColorB COutlineColorA "
    "CPartsHair CPartsFace CPartsBody HPartsAc CPartsAngle CPartsMaterial CPartsLayout HPartsMovable CLastVisibleType "
    "GModelSkirtClothNodeInfo GDessindollShapeInfo GDessindollBoneInfo BScaleFloat BSkirtGravity BSkirtSpryness "
    "BSkirtBendSpring AFacialCategory AFacialDetailEyes AFacialDetailMouth AModelDocVer AGroundToeAutoPosition BGroundHeight "
    "APartsTransform AForcedTextureOff DModelNameForGUI AIsModelVisible AIsModelEditLocked KNextIndex CModelNodeInfoCount "
    "EModelNodeInfoFirstIndex:ModelNodeInfo3D CModelNnbNodeInfoCount EModelNnbNodeInfoFirstIndex:ModelNodeInfo3D"},
  {"ModelNodeInfo3D",0,
    "ICanvasId JLayerId LNodeName FNodeRotationR FNodeRotationVX FNodeRotationVY FNodeRotationVZ FNodeTranslationX "
    "FNodeTranslationY FNodeTranslationZ FNodeScaleX FNodeScaleY FNodeScaleZ ANodeTreeGUIOpened ANodeTreeGUIVisible KNextIndex"},
  {"Manager3DOd",0,
    "ICanvasId JLayerId BCanvasRectLeft BCanvasRectTop BCanvasRectRight BCanvasRectBottom BLayerFrustumAxisPtX "
    "BLayerFrustumAxisPtY ACameraNearFarAutoSet GSceneData GMultiViewTargetPosition BMultiViewZoom "
    "GMultiViewPresetCameraFrustum AMultiViewPresetCameraOrthographic BMultiViewPresetCameraTwist "
    "GMultiViewPresetCameraPosition GMultiViewPresetCameraRotate BMultiViewPresetCameraDistance GMultiViewPresetCameraUpGuide "
    "GMultiViewNearClipEnable GMultiViewNearClipPosition"},
  {"RulerParallel",0,"ICanvasId JLayerId KNextIndex CSnap FRotate FCenterX FCenterY"},
  {"RulerCurveParallel",0,"ICanvasId JLayerId KNextIndex CSnap CCurveKind HPointData"},
  {"RulerMultiCurve",0,"ICanvasId JLayerId KNextIndex CSnap CCurveKind FOffsetAngle FCenterX FCenterY HPointData"},
  {"RulerEmit",0,"ICanvasId JLayerId KNextIndex CSnap FCenterX FCenterY"},
  {"RulerCurveEmit",0,"ICanvasId JLayerId KNextIndex CSnap HPointData ACurveKind"},
  {"RulerConcentricCircle",0,"ICanvasId JLayerId KNextIndex CSnap FRadiusX FRadiusY FRotate FCenterX FCenterY"},
  {"RulerGuide",0,"ICanvasId JLayerId KNextIndex CSnap CIsHorz FCenterX FCenterY"},
  {"RulerVanishPoint",0,"ICanvasId JLayerId KNextIndex CFlag FVanishPointX FVanishPointY FParallelAngle CGuideNumber CGuideDataSize HGuide"},
  {"RulerPerspective",0,
    "ICanvasId JLayerId KNextIndex EFirstVanishIndex:RulerVanishPoint CFlag APerspectiveType FEyeLevelHandleX FEyeLevelHandleY "
    "FMoveHandleX FMoveHandleY FGridOriginX FGridOriginY CGridFlag FGridSize FCameraNear CDistortion FDistortionWeight "
    "CInitializedLens FLensRadius BLensRadiusEditHandleAngle FLensCenterX FLensCenterY CcenterGuideNumber CcenterGuideDataSize "
    "HcenterGuidePosition"},
  {"RulerSymmetry",0,"ICanvasId JLayerId KNextIndex CSnap CLineNumber CLineSymmetry FRotate FCenterX FCenterY"},
  {"SpecialRulerManager",0,
    "ICanvasId JLayerId EFirstParallel:RulerParallel EFirstCurveParallel:RulerCurveParallel EFirstMultiCurve:RulerMultiCurve "
    "EFirstEmit:RulerEmit EFirstCurveEmit:RulerCurveEmit EFirstConcentricCircle:RulerConcentricCircle EFirstGuide:RulerGuide "
    "EFirstPerspective:RulerPerspective EFirstSymmetry:RulerSymmetry"},
  {"StreamLine",0,
    "ICanvasId JLayerId CKind HShapeCurve HBaseCurve ABrushStyleIndex BOffsetAngle ARandomSeed AMaxLineNumber BLineLength "
    "AUseLineLengthDisturb BLineLengthDisturb BBrushSize AUseBrushSizeDisturb BBrushSizeDisturb AUseIntervalAngle "
    "BIntervalAngle BIntervalDistance AUseIntervalDisturb BIntervalDisturb ABasePointType AUseStartGapDisturb BStartGapDisturb "
    "AUseGroup AGroupSize AUseGroupDisturb BGroupDisturb AGroupGap AUseJag AJagNumber BJagLength AMainRed AMainGreen AMainBlue "
    "ASubRed ASubGreen ASubBlue AUseFill BFillOpacity AInOutType AUseIn BInLength BInRatio AUseOut BOutLength BOutRatio"},
  {"SpeechSynthesis",0,
    "ICanvasId JLayerId NBankId QItemId LSpeakParamLibName LSpeakParamCharaName FSpeakParamOjtSpeed FSpeakParamOjtPitch "
    "FSpeakParamOjtIntonation FSpeakParamOjtVolume FSpeakParamOjt0 FSpeakParamOjt1 FSpeakParamOjt2 CSpeakParamOjtType "
    "FSpeakParamAitSpeed FSpeakParamAitPitch FSpeakParamAitIntonation CSpeakParamMttSpeed CSpeakParamMttPitch "
    "CSpeakParamMttIntonation CSpeakParamMttPriority CSpeakParamCcsSpeed CSpeakParamCcsPitch CSpeakParamCcsIntonation "
    "LSpeakParamCcsEmotion"},
  {"Canvas",2,
    "CCanvasUnit FCanvasWidth FCanvasHeight FCanvasResolution CCanvasChannelBytes ACanvasDefaultChannelOrder "
    "ACanvasDefaultColorTypeIndex ACanvasDefaultColorBlackChecked ACanvasDefaultColorWhiteChecked ECanvasRootFolder:Layer "
    "CCanvasCurrentLayer DCanvasSrcProfileName GCanvasSrcProfile DCanvasDstProfileName GCanvasDstProfile ACanvasRenderingIntent "
    "ACanvasUseLibraryType ACanvasDoSimulateColor DCanvasSimulateSrcProfileName GCanvasSimulateSrcProfile "
    "DCanvasSimulateDstProfileName GCanvasSimulateDstProfile ACanvasSimulateRenderingIntent ACanvasSimulateUseLibraryType "
    "ACanvasProgressStep ACanvasDoublePage ACanvasRenderMipmapForceSaved ACanvasWorkTime AShowGrid BGridDitch AGridDitchUnit "
    "AGridDivide AGridOriginType BGridOriginX AGridOriginXUnit BGridOriginY AGridOriginYUnit AShowToneArea "
    "AShowToneAreaWithImage LBankItemUuid EBrushStyleManager:BrushStyleManager CBrushStyleReadProtect070 "
    "RCanvas3DModelDataLoaderIndex:ModelData3D BRulerRotateCenterX BRulerRotateCenterY ACropFrameOptionFlag ACropFrameUnitKind "
    "BCropFrameWidth BCropFrameHeight BCropFrameDitch BCropFrameInnerWidth BCropFrameInnerHeight BCropFrameInnerOffsetX "
    "BCropFrameInnerOffsetY BCropFrameMergeDitch ACropFrameShow ACropFrameCropOffsetX ACropFrameCropOffsetY "
    "ACropFrameSafeMarginLeft ACropFrameSafeMarginTop ACropFrameSafeMarginRight ACropFrameSafeMarginBottom "
    "ACropFrameInnerOffsetBasePosition ACropFrameDesignationType AComicStoryLayerCreated AComicNombreLayerCreated "
    "AComicStoryRightLayerCreated AComicNombreRightLayerCreated DComicStoryStoryName AComicStoryUseStoryIndex "
    "AComicStoryStoryIndex DComicStorySubTitle AComicStoryStoryPosition DComicStoryAuthorName AComicStoryAuthorPosition "
    "AComicStoryUsePageNumber AComicStoryPageNumberStart AComicStoryPageNumberPosition AComicStoryNombreStart "
    "DComicStoryNombreFont BComicStoryNombreFontSize DComicStoryNombreFontPostScriptName AComicStoryUseShownNombre "
    "AComicStoryNombrePosition DComicStoryNombrePrefix DComicStoryNombreSuffix AComicStoryUseHiddenNombre "
    "AComicStoryNombreColor AComicStoryNombreUseEdge BComicStoryNombreEdgeWidth AComicStoryNombreEdgeUnit "
    "BComicStoryYPageNombreOffset AComicStoryYPageNombreOffsetUnit AComicBindPosition AComicPageIndex AComicIsLeftPage "
    "DComicStoryBackupNombreFont BComicStoryBackupNombreFontSize AComicStoryBackupNombrePosition AComicStoryBackupNombreColor "
    "AComicStoryBackupNombreUseEdge BComicStoryBackupNombreEdgeWidth AComicStoryBackupNombreEdgeUnit AComicStoryNeedRefresh "
    "AComicHasComicCover AComicHasDoubleCover AOnionSkinStatus AOnionSkinSettingRegisted AOnionSkinPrevDisplayCount "
    "AOnionSkinNextDisplayCount AOnionSkinUseOpacity AOnionSkinStartOpacity AOnionSkinStepOpaciy AOnionSkinUseColor "
    "AOnionSkinHalfColor AOnionSkinFrontColorRed AOnionSkinFrontColorGreen AOnionSkinFrontColorBlue AOnionSkinBehindColorRed "
    "AOnionSkinBehindColorGreen AOnionSkinBehindColorBlue ATimeLineFrameDisplay ATimeLineEditMode ATimeLineUseNameFormat "
    "ATimeLineNameFormat ATimeLineResizeQuality BLightTableRotateCenterX BLightTableRotateCenterY ALightTableEnable "
    "ALightTableFixTarget ALightTableEnableWhenSave ALightTableReferCommonOpacity RTimeLapseManagerIndex:TimeLapseManager "
    "ATimeLapseCodec"},
  {"BrushEffectorGraphData",0,"ICanvasId KNextIndex CControlNumber CControlDataSize HControlPoints"},
  {"BrushPatternImage",0,"ICanvasId KNextIndex HUuid DName EMipmap:Mipmap"},
  {"BrushPatternStyle",0,"ICanvasId KNextIndex CImageNumber HImageIndex AOrderType AReverse AReverse2"},
  {"BrushFixedSpray",0,"ICanvasId KNextIndex CPlotNumber CPlotDataSize HPlotPoints"},
  {"BrushStyle",0,
    "ICanvasId KNextIndex KDualStyleIndex CStyleFlag BPenRadius GSizeEffector BFlowBase GFlowEffector AAntiAlias "
    "AMipmapIndexToPlot BHardness BIntervalBase GIntervalEffector AAutoIntervalType BThicknessBase GThicknessEffector "
    "BRotationBase BRotationInSprayBase ARotationEffector BRotationRandom ARotationEffectorInSpray BRotationRandomInSpray "
    "CPatternStyle:BrushPatternStyle ACompositeMode ADualCompositeMode ATexturePattern:BrushPatternImage ATextureFlag "
    "ATextureComposite BTextureScale BTextureRotate BTextureOffsetX BTextureOffsetY BTextureBrightness BTextureContrast "
    "BTextureDensityBase GTextureDensityEffector AUseWaterColor AWaterColorType ABrushColorMixingMode ABrushLMSLinearity "
    "BMixColorBase GMixColorEffector BMixAlphaBase GMixAlphaEffector BColorExtension ABlurKind BBlurBase GBlurEffector "
    "BSubColorBase GSubColorEffector BHueChangeBase GHueChangeEffector BSaturationChangeBase GSaturationChangeEffector "
    "BValueChangeBase GValueChangeEffector AChangeDrawColorTarget ASprayFlag BSpraySizeBase GSpraySizeEffector "
    "BSprayDensityBase GSprayDensityEffector BSprayBias CFixedSpray:BrushFixedSpray AWaterEdgeFlag BWaterEdgeRadius "
    "BWaterEdgeAlphaPower BWaterEdgeValuePower BWaterEdgeBlur"},
  {"FillStyle",0,"ICanvasId KNextIndex AStyleFlag AAntiAlias ACompositeMode ATextureDensity"},
  {"BrushStyleManager",0,
    "ICanvasId EFirstGraphData:BrushEffectorGraphData EFirstPatternImage:BrushPatternImage EFirstPattern:BrushPatternStyle "
    "EFirstPatternStyle:BrushPatternStyle EFirstFixedSpray:BrushFixedSpray EFirstBrushStyle:BrushStyle "
    "EFirstFillStyle:FillStyle"},
  {"ModelData3D",0,"ICanvasId GLayer3DModelData"},
  {"TimeLapseBlob",0,"ICanvasId TNextIndex ABlobOffset ABlobSize ABlobSizeCompressed ABlobType GBlobData"},
  {"TimeLapseRecord",0,"ICanvasId TNextIndex DEncoderName AEncoderSequence RBlobFirstIndex:TimeLapseBlob"},
  {"TimeLapseManager",0,"ICanvasId RRecordFirstIndex:TimeLapseRecord"},
  {"CanvasPreview",0,"ICanvasId AImageType GImageWidth AImageHeight GImageData"},
  {"CanvasNode",0,
    "DName KNextIndex KFirstChildIndex aSelectedIndex ECanvasIndex:Canvas ECanvasThumbnail:Mipmap APageFlag DMemo DBookBindMemo "
    "ABookBindWarning ABookBindWarningDef LLinkPath ALinkWriteYear ALinkWriteMonth ALinkWriteDay ALinkWriteHour "
    "ALinkWriteMinute ALinkWriteSecond CLinkIsFolder CLinkUnit FLinkWidth FLinkHeight FLinkResolution"},
  {"CanvasItem",2048,
    "NBankId SItemNextItemMainIndex:CanvasItem EItemBinaryMainIndex:CanvasItemBinary LItemUuid LItemType LItemCaption "
    "HItemThumbnail LItemDataHoldMethod AItemRegistedDirect LItemFileExtension HItemExternalFilePath CItemExternalFilePathType "
    "AItemImportYear AItemImportMonth AItemImportDay AItemImportHour AItemImportMinute AItemImportSecond AItemImportIndex "
    "AItemVersion ACanvasItemSourceIsMadeByCanvasItemMaker DCanvasItemSourceFileName ACanvasItemSourceMaterialOwnerUserId "
    "ACanvasItemSourceMaterialAssetsContentId DCanvasItemSourceMaterialRevision ACanvasItemSourceMaterialIsUploadable "
    "LkLabelItem3DDataID"},
  {"CanvasItemBinary",0,"NBankId QItemId HItemBinaryData"},
  {"Canvas3DModelLoader",0,"NBankId HModelData LModelUuid CModelType KNextIndex"},
  {"Canvas3DModelBank",0,"NBankId HBankData EFirstLoaderIndex:Canvas3DModelLoader"},
  {"CanvasItemBank",1024,"EBankRootItemMainIndex:CanvasItem EModelBankMainIndex:Canvas3DModelBank"},
  {"Track",4096,
    "NBankId QItemId cTrackNextIndex HTrackActionMixer CTrackActionMixerSize GTrackActionMixer2 ATrackActionMixer2Size "
    "HTrackValueMap HTrackUuid HLayerUuidWithTrack HTrackLayerObjectUuid CTrackKind ATrackOpen ATrackOptionFlag "
    "ATrackContentOpen CActionMixerPlayType RTrackLabelFirstIndex:TimeLineLabel GPoseCorrectionObject"},
  {"TimeLineLabel",0,"NBankId QItemId YTrackId KLabelNextIndex DLabelName BLabelFrame ALabelType FLabelLength"},
  {"TimeLine",2048,
    "NBankId SNextTimeLine:TimeLine UNextScenario:Scenario EFirstTrack:Track RLabelFirstIndex:TimeLineLabel GTimeLineUuid "
    "DTimeLineName ASceneIndexForName ACutIndexForName BFrameRate BStartFrame BEndFrame BSmallestStartFrame BBiggestEndFrame "
    "BCurrentFrame AGuidelineFrameRate"},
  {"SituationCast",0,"ICanvasId NBankId QItemId KNextIndex LCharacter DFace DHair DBody DAccessory ESpeakParam:SpeechSynthesis"},
  {"SituationSet",0,"ICanvasId NBankId QItemId LRoom LSituation EFirstCast:SituationCast"},
  {"Scenario",2048,
    "NBankId UNextTimeLine:TimeLine SNextScenario:Scenario ESituation:SituationSet GScenarioUuid DScenarioName DSentence "
    "BPhysicsLayerGroundHeight APhysicsLayerSetting APhysicsLayerOnlySkirt BPhysicsLayerObjectSkirtGravity "
    "BPhysicsLayerObjectSkirtSpryness BPhysicsLayerObjectSkirtBendSpring APhysicsLayerObjectToeAutoPosition "
    "ARenderingOutlineEnable BRenderingOutlineWidth ARenderingOutlineColorR ARenderingOutlineColorG ARenderingOutlineColorB "
    "ARenderingOutlineColorA ARenderingBackfaceCullingEnable ARenderingLightRecieved BRenderingCameraFrustumNear "
    "BRenderingCameraFrustumFar ARenderingCameraFrustumNearFarAutoSet ARenderingLighting ARenderingDrawTexture "
    "ARenderingShadowEnable ARenderingAlphaTestEnabl BRenderingAlphaTestValue ARenderingShadingKind ARenderingTextureFilterKind"},
  {"AnimationCutBank",1024,"EFirstTimeLine:TimeLine EFirstScenario:Scenario ACurrentIndex AEnable ZFlagScenarioV155"},
  {"LayerComp",2048,"NBankId SCompNextIndex:LayerComp GCompUuid DCompName HCompLayerInfo"},
  {"LayerCompManager",1024,"EFirstLayerCompIndex:LayerComp ELastStateLayerCompIndex:LayerComp AAppliedLayerCompIndex"},
  {"Project",1,
    "CProjectCanvas:Canvas CProjectItemBank:CanvasItemBank CProjectCutBank:AnimationCutBank "
    "AProjectLayerCompManager:LayerCompManager DProjectName DProjectInternalVersion AProjectProgressStep CCopiedCanvasIndex "
    "CProjectRootCanvasNode:CanvasNode DComicStoryStoryName AComicStoryUseStoryIndex AComicStoryStoryIndex DComicStorySubTitle "
    "AComicStoryStoryPosition DComicStoryAuthorName AComicStoryAuthorPosition AComicStoryUsePageNumber "
    "AComicStoryPageNumberStart AComicStoryPageNumberPosition AComicStoryNombreStart DComicStoryNombreFont "
    "BComicStoryNombreFontSize DComicStoryNombreFontPostScriptName AComicStoryUseShownNombre AComicStoryNombrePosition "
    "DComicStoryNombrePrefix DComicStoryNombreSuffix AComicStoryUseHiddenNombre AComicStoryNombreColor AComicStoryNombreUseEdge "
    "BComicStoryNombreEdgeWidth AComicStoryNombreEdgeUnit BComicStoryYPageNombreOffset AComicStoryYPageNombreOffsetUnit "
    "ADefaultPageUnit BDefaultPageWidth BDefaultPageHeight BDefaultPageResolution ADefaultPageChannelBytes "
    "ADefaultPageChannelOrder ADefaultPageUsePaper ADefaultPagePaperRed ADefaultPagePaperGreen ADefaultPagePaperBlue "
    "ADefaultPageUseCropFrame ADefaultPageCropOptionFlag BDefaultPageCropWidth BDefaultPageCropHeight BDefaultPageCropDitch "
    "BDefaultPageCropOffsetX BDefaultPageCropOffsetY BDefaultPageCropInnerWidth BDefaultPageCropInnerHeight "
    "BDefaultPageCropInnerOffsetX BDefaultPageCropInnerOffsetY BDefaultPageCropMergeDitch BDefaultPageSafeMarginLeft "
    "BDefaultPageSafeMarginRight BDefaultPageSafeMarginTop BDefaultPageSafeMarginBottom ADefaultPageUseTemplate "
    "DDefaultPageTemplatePath DDefaultPageTemplatePath2 DDefaultPageTemplateName ADefaultPageIsUserTemplate "
    "ADefaultPageDoublePage DDefaultPagePresetID ADefaultPageCheckBookBinding ADefaultPageRecordTimeLapse "
    "GDefaultSrcPageColorProfile GDefaultSimulatePageColorProfile ADefaultPageTimeLapseCodec DDefaultPageTemplateUUID "
    "ADefaultPageCelUseTemplate DDefaultPageCelTemplatePath DDefaultPageCelTemplatePath2 DDefaultPageCelTemplateName "
    "ADefaultPageCelIsUserTemplate BDefaultCoverResolution ADefaultCoverChannelBytes ADefaultCoverUsePaper "
    "ADefaultCoverPaperRed ADefaultCoverPaperGreen ADefaultCoverPaperBlue ADefaultPageUseDefaultCoverInfo "
    "ADefaultCoverUseTemplate DDefaultCoverTemplatePath DDefaultCoverTemplatePath2 DDefaultCoverTemplateName "
    "ADefaultCoverIsUserTemplate GDefaultCoverSrcColorProfile GDefaultCoverSimulateColorProfile DDefaultCoverTemplateUUID "
    "DDefaultPageSettingType WWebCooperationUploadUrl WWebCooperationUploadToken"},
};
