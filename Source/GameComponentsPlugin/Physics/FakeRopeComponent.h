#pragma once

#include <Core/World/ComponentManager.h>
#include <GameEngine/Physics/RopeSimulator.h>

//////////////////////////////////////////////////////////////////////////

class PL_GAMECOMPONENTS_DLL plFakeRopeComponentManager : public plComponentManager<class plFakeRopeComponent, plBlockStorageType::FreeList>
{
public:
  plFakeRopeComponentManager(plWorld* pWorld);
  ~plFakeRopeComponentManager();

  virtual void Initialize() override;

private:
  void UpdateCollisionsPreAsync(const plWorldModule::UpdateContext& context);
  void Update(const plWorldModule::UpdateContext& context);
};

//////////////////////////////////////////////////////////////////////////

/// \brief Simulates the behavior of a rope/cable without physical two-way interaction with the world.
///
/// This component is mainly used for decorative purposes to add things like power lines, cables and ropes
/// that hang in a level and should swing in the wind. By default it uses LegacyVerlet without collisions.
/// Opting into the AVBD solver enables inextensible segments, optional bending stiffness, and opt-in
/// one-way world collision queries.
///
/// Prefer to use this over e.g. the plJoltRopeComponent, when two-way physical interaction isn't needed.
class PL_GAMECOMPONENTS_DLL plFakeRopeComponent : public plComponent
{
  PL_DECLARE_COMPONENT_TYPE(plFakeRopeComponent, plComponent, plFakeRopeComponentManager);

  //////////////////////////////////////////////////////////////////////////
  // plComponent

public:
  virtual void SerializeComponent(plWorldWriter& inout_stream) const override;
  virtual void DeserializeComponent(plWorldReader& inout_stream) override;

  virtual void OnActivated() override;
  virtual void OnDeactivated() override;

  //////////////////////////////////////////////////////////////////////////
  // plFakeRopeComponent

public:
  plFakeRopeComponent();
  ~plFakeRopeComponent();

  /// Of how many pieces the rope is made up.
  plUInt16 m_uiPieces = 16; // [ property ]

  void SetAnchor1Reference(const char* szReference); // [ property ]
  void SetAnchor2Reference(const char* szReference); // [ property ]

  /// \brief The first game object to attach to.
  void SetAnchor1(plGameObjectHandle hActor);
  /// \brief The second game object to attach to.
  void SetAnchor2(plGameObjectHandle hActor);

  /// \brief How much the rope should sag. A value of 0 means it should be absolutely straight.
  void SetSlack(float fVal);
  float GetSlack() const { return m_fSlack; }

  /// \brief If true, the rope will be fixed to the first anchor, otherwise it will start there but then fall down.
  void SetAttachToAnchor1(bool bVal);
  /// \brief If true, the rope will be fixed to the second anchor, otherwise it will start there but then fall down.
  void SetAttachToAnchor2(bool bVal);
  bool GetAttachToAnchor1() const;
  bool GetAttachToAnchor2() const;

  /// \brief Severs the rope at one end: it stays attached to the other anchor and swings loose (a shot power cable).
  void Cut(bool bDetachAnchor2); // [ scriptable ]

  /// How quickly a swinging rope comes to a stop.
  float m_fDamping = 0.5f; // [ property ]

  /// Selects the simulation solver for this rope (LegacyVerlet default, AVBD opt-in).
  void SetSolver(plEnum<plPhysicsSimulatorSolver> solver);                // [ property ]
  plEnum<plPhysicsSimulatorSolver> GetSolver() const { return m_Solver; } // [ property ]

  /// AVBD iterations per 60 Hz substep (0 uses CVar Physics.Simulators.AvbdIterations).
  plUInt8 m_uiSolverIterations = 0; // [ property ]

  /// AVBD stretch stiffness (0 = hard/inextensible via Augmented Lagrangian, > 0 = finite stiffness in N/m).
  float m_fStretchStiffness = 0.0f; // [ property ]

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

private:
  plResult ConfigureRopeSimulator();
  void SyncSolverSettings();
  void UpdateCollisionsPreAsync();
  void SendCurrentPose();
  void SendPreviewPose();
  void RuntimeUpdate();

  plGameObjectHandle m_hAnchor1;
  plGameObjectHandle m_hAnchor2;

  float m_fSlack = 0.0f;
  plUInt32 m_uiPreviewHash = 0;

  // if the owner or the anchor object are flagged as 'dynamic', the rope must follow their movement
  // otherwise it can skip some update steps
  bool m_bIsDynamic = true;
  plUInt8 m_uiCheckEquilibriumCounter = 0;
  plUInt8 m_uiSleepCounter = 0;
  plRopeSimulator m_RopeSim;
  float m_fWindInfluence = 0.0f;
  plEnum<plPhysicsSimulatorSolver> m_Solver = plPhysicsSimulatorSolver::LegacyVerlet;

private:
  const char* DummyGetter() const { return nullptr; }
};
