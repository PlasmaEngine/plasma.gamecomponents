#pragma once

#include <GameEngine/Physics/ClothSheetSimulator.h>
#include <RendererCore/Components/RenderComponent.h>
#include <RendererCore/Pipeline/RenderData.h>

using plMaterialResourceHandle = plTypedResourceHandle<class plMaterialResource>;
using plDynamicMeshBufferResourceHandle = plTypedResourceHandle<class plDynamicMeshBufferResource>;

//////////////////////////////////////////////////////////////////////////

class PL_GAMECOMPONENTS_DLL plClothSheetComponentManager : public plComponentManager<class plClothSheetComponent, plBlockStorageType::FreeList>
{
public:
  plClothSheetComponentManager(plWorld* pWorld);
  ~plClothSheetComponentManager();

  virtual void Initialize() override;

private:
  void UpdateCollisionsPreAsync(const plWorldModule::UpdateContext& context);
  void Update(const plWorldModule::UpdateContext& context);
  void UpdateBounds(const plWorldModule::UpdateContext& context);
};

//////////////////////////////////////////////////////////////////////////

/// \brief Flags for how a piece of cloth should be simulated.
struct PL_GAMECOMPONENTS_DLL plClothSheetFlags
{
  using StorageType = plUInt16;

  enum Enum
  {
    FixedCornerTopLeft = PL_BIT(0),     ///< This corner can't move.
    FixedCornerTopRight = PL_BIT(1),    ///< This corner can't move.
    FixedCornerBottomRight = PL_BIT(2), ///< This corner can't move.
    FixedCornerBottomLeft = PL_BIT(3),  ///< This corner can't move.
    FixedEdgeTop = PL_BIT(4),           ///< This entire edge can't move.
    FixedEdgeRight = PL_BIT(5),         ///< This entire edge can't move.
    FixedEdgeBottom = PL_BIT(6),        ///< This entire edge can't move.
    FixedEdgeLeft = PL_BIT(7),          ///< This entire edge can't move.

    Default = FixedEdgeTop
  };

  struct Bits
  {
    StorageType FixedCornerTopLeft : 1;
    StorageType FixedCornerTopRight : 1;
    StorageType FixedCornerBottomRight : 1;
    StorageType FixedCornerBottomLeft : 1;
    StorageType FixedEdgeTop : 1;
    StorageType FixedEdgeRight : 1;
    StorageType FixedEdgeBottom : 1;
    StorageType FixedEdgeLeft : 1;
  };
};

PL_DECLARE_REFLECTABLE_TYPE(PL_GAMECOMPONENTS_DLL, plClothSheetFlags);

/// \brief Simulates a rectangular piece of cloth.
///
/// By default uses LegacyVerlet without world collisions. Opting into the AVBD solver enables
/// inextensible constraints, shear/bend stiffness, and optional one-way world collisions.
/// The component samples the wind simulation and applies wind forces to the cloth.
class PL_GAMECOMPONENTS_DLL plClothSheetComponent : public plRenderComponent
{
  PL_DECLARE_COMPONENT_TYPE(plClothSheetComponent, plRenderComponent, plClothSheetComponentManager);

  //////////////////////////////////////////////////////////////////////////
  // plComponent

public:
  virtual void SerializeComponent(plWorldWriter& inout_stream) const override;
  virtual void DeserializeComponent(plWorldReader& inout_stream) override;

protected:
  virtual void OnActivated() override;
  virtual void OnSimulationStarted() override;
  virtual void OnDeactivated() override;

  //////////////////////////////////////////////////////////////////////////
  // plRenderComponent

public:
  virtual plResult GetLocalBounds(plBoundingBoxSphere& ref_bounds, bool& ref_bAlwaysVisible, plMsgUpdateLocalBounds& ref_msg) override;

private:
  void OnMsgExtractRenderData(plMsgExtractRenderData& msg) const;

  //////////////////////////////////////////////////////////////////////////
  // plClothSheetComponent

public:
  plClothSheetComponent();
  ~plClothSheetComponent();

  /// Sets the world-space size of the cloth.
  void SetSize(plVec2 vVal);                 // [ property ]
  plVec2 GetSize() const { return m_vSize; } // [ property ]

  /// Sets of how many pieces the cloth is made up.
  ///
  /// More pieces cost more performance to simulate the cloth.
  /// A size of 32x32 is already quite performance intensive. Use as few segments as possible.
  /// For many cases 8x8 or 12x12 should already be good enough.
  /// With LegacyVerlet, more segments also increase sag; with AVBD, stretch remains minimal.
  void SetSegments(plVec2U32 vVal);                     // [ property ]
  plVec2U32 GetSegments() const { return m_vSegments; } // [ property ]

  /// How much sag the cloth should have along each axis.
  void SetSlack(plVec2 vVal);                  // [ property ]
  plVec2 GetSlack() const { return m_vSlack; } // [ property ]

  /// A factor to tweak how strong the wind can push the cloth.
  float m_fWindInfluence = 0.3f; // [ property ]

  /// Damping slows down cloth movement over time. Higher values make it stop sooner and also improve performance.
  float m_fDamping = 0.5f; // [ property ]

  /// Tint color for the cloth material.
  plColor m_Color = plColor::White; // [ property ]

  /// Sets where the cloth is attached to the world.
  void SetFlags(plBitflags<plClothSheetFlags> flags);                // [ property ]
  plBitflags<plClothSheetFlags> GetFlags() const { return m_Flags; } // [ property ]

  /// Selects the simulation solver for this cloth sheet (LegacyVerlet default, AVBD opt-in).
  void SetSolver(plEnum<plPhysicsSimulatorSolver> solver);                           // [ property ]
  plEnum<plPhysicsSimulatorSolver> GetSolver() const { return m_Solver; }            // [ property ]

  /// AVBD iterations per 60 Hz substep (0 uses CVar Physics.Simulators.AvbdIterations).
  plUInt8 m_uiSolverIterations = 0; // [ property ]

  /// AVBD stretch stiffness (0 = hard/inextensible via Augmented Lagrangian, > 0 = finite stiffness in N/m).
  float m_fStretchStiffness = 0.0f; // [ property ]

  /// AVBD diagonal shear stiffness (0 = disabled, > 0 = finite stiffness in N/m).
  float m_fShearStiffness = 500.0f; // [ property ]

  /// AVBD 2-hop bending stiffness (0 = disabled, > 0 = finite stiffness in N/m).
  float m_fBendStiffness = 0.0f; // [ property ]

  /// Opt-in one-way world collision queries (AVBD only; off by default).
  bool m_bEnableCollisions = false; // [ property ]

  /// Physics collision layer queried when EnableCollisions is true.
  plUInt8 m_uiCollisionLayer = 0; // [ property ]

  /// Contact thickness margin (meters) used when EnableCollisions is true.
  float m_fCollisionMargin = 0.02f; // [ property ]

  /// Coulomb friction coefficient used when EnableCollisions is true.
  float m_fFriction = 0.5f; // [ property ]

  plMaterialResourceHandle m_hMaterial;                              // [ property ]

private:
  void UpdateCollisionsPreAsync();
  void Update();
  void UpdateClothMesh();
  void SetupCloth();
  void SyncSolverSettings();

  plVec2 m_vSize;
  plVec2 m_vSlack;
  plVec2U32 m_vSegments;
  plBitflags<plClothSheetFlags> m_Flags;
  plEnum<plPhysicsSimulatorSolver> m_Solver = plPhysicsSimulatorSolver::LegacyVerlet;

  plUInt8 m_uiSleepCounter = 0;
  plUInt8 m_uiCheckEquilibriumCounter = 0;
  mutable plInstanceDataOffset m_InstanceDataOffset;

  plClothSimulator m_Simulator;

  plBoundingBox m_Bbox;
  plDynamicMeshBufferResourceHandle m_hDynamicMeshBuffer;
};
