#include <GameComponentsPlugin/GameComponentsPCH.h>

#include <Core/Interfaces/PhysicsWorldModule.h>
#include <Core/Interfaces/WindWorldModule.h>
#include <Core/WorldSerializer/WorldReader.h>
#include <Core/WorldSerializer/WorldWriter.h>
#include <GameComponentsPlugin/Physics/FakeRopeComponent.h>
#include <RendererCore/AnimationSystem/Declarations.h>

// clang-format off
PL_BEGIN_COMPONENT_TYPE(plFakeRopeComponent, 4, plComponentMode::Static)
  {
    PL_BEGIN_PROPERTIES
    {
      PL_ACCESSOR_PROPERTY("Anchor1", DummyGetter, SetAnchor1Reference)->AddAttributes(new plGameObjectReferenceAttribute()),
      PL_ACCESSOR_PROPERTY("Anchor2", DummyGetter, SetAnchor2Reference)->AddAttributes(new plGameObjectReferenceAttribute()),
      PL_ACCESSOR_PROPERTY("AttachToAnchor1", GetAttachToAnchor1, SetAttachToAnchor1)->AddAttributes(new plDefaultValueAttribute(true)),
      PL_ACCESSOR_PROPERTY("AttachToAnchor2", GetAttachToAnchor2, SetAttachToAnchor2)->AddAttributes(new plDefaultValueAttribute(true)),
      PL_MEMBER_PROPERTY("Pieces", m_uiPieces)->AddAttributes(new plDefaultValueAttribute(32), new plClampValueAttribute(2, 200)),
      PL_ACCESSOR_PROPERTY("Slack", GetSlack, SetSlack)->AddAttributes(new plDefaultValueAttribute(0.2f)),
      PL_MEMBER_PROPERTY("Damping", m_fDamping)->AddAttributes(new plDefaultValueAttribute(0.5f), new plClampValueAttribute(0.0f, 1.0f)),
      PL_MEMBER_PROPERTY("WindInfluence", m_fWindInfluence)->AddAttributes(new plDefaultValueAttribute(0.2f), new plClampValueAttribute(0.0f, 10.0f)),
      PL_ENUM_ACCESSOR_PROPERTY("Solver", plPhysicsSimulatorSolver, GetSolver, SetSolver),
      PL_MEMBER_PROPERTY("SolverIterations", m_uiSolverIterations)->AddAttributes(new plDefaultValueAttribute(0), new plClampValueAttribute(0, 32)),
      PL_MEMBER_PROPERTY("StretchStiffness", m_fStretchStiffness)->AddAttributes(new plDefaultValueAttribute(0.0f), new plClampValueAttribute(0.0f, 1.0e7f)),
      PL_MEMBER_PROPERTY("BendStiffness", m_fBendStiffness)->AddAttributes(new plDefaultValueAttribute(0.0f), new plClampValueAttribute(0.0f, 1.0e7f)),
      PL_MEMBER_PROPERTY("EnableCollisions", m_bEnableCollisions)->AddAttributes(new plDefaultValueAttribute(false)),
      PL_MEMBER_PROPERTY("CollisionLayer", m_uiCollisionLayer)->AddAttributes(new plDynamicEnumAttribute("PhysicsCollisionLayer")),
      PL_MEMBER_PROPERTY("CollisionMargin", m_fCollisionMargin)->AddAttributes(new plDefaultValueAttribute(0.02f), new plClampValueAttribute(0.0f, 0.5f)),
      PL_MEMBER_PROPERTY("Friction", m_fFriction)->AddAttributes(new plDefaultValueAttribute(0.5f), new plClampValueAttribute(0.0f, 2.0f)),
    }
    PL_END_PROPERTIES;
    PL_BEGIN_FUNCTIONS
    {
      PL_SCRIPT_FUNCTION_PROPERTY(Cut, In, "bDetachAnchor2"),
    }
    PL_END_FUNCTIONS;
    PL_BEGIN_ATTRIBUTES
    {
      new plCategoryAttribute("Effects/Ropes"),
    }
    PL_END_ATTRIBUTES;
  }
PL_END_DYNAMIC_REFLECTED_TYPE;
// clang-format on

plFakeRopeComponent::plFakeRopeComponent() = default;
plFakeRopeComponent::~plFakeRopeComponent() = default;

void plFakeRopeComponent::SetSolver(plEnum<plPhysicsSimulatorSolver> solver)
{
  if (m_Solver == solver)
    return;

  m_Solver = solver;
  m_uiPreviewHash = 0;
  m_uiSleepCounter = 0;
  m_RopeSim.m_Solver = solver;
  m_RopeSim.ResetAvbdState();
}

void plFakeRopeComponent::SyncSolverSettings()
{
  m_RopeSim.m_Solver = m_Solver;
  m_RopeSim.m_AvbdSettings.m_uiIterations = m_uiSolverIterations;
  m_RopeSim.m_AvbdSettings.m_fStretchStiffness = m_fStretchStiffness;
  m_RopeSim.m_AvbdSettings.m_fBendStiffness = m_fBendStiffness;
  m_RopeSim.m_AvbdSettings.m_fContactMargin = m_fCollisionMargin;
  m_RopeSim.m_AvbdSettings.m_fFriction = m_fFriction;
}

void plFakeRopeComponent::SerializeComponent(plWorldWriter& inout_stream) const
{
  SUPER::SerializeComponent(inout_stream);
  auto& s = inout_stream.GetStream();

  s << m_uiPieces;
  s << m_fSlack;
  s << m_fDamping;
  s << m_RopeSim.m_bFirstNodeIsFixed;
  s << m_RopeSim.m_bLastNodeIsFixed;

  inout_stream.WriteGameObjectHandle(m_hAnchor1);
  inout_stream.WriteGameObjectHandle(m_hAnchor2);

  s << m_fWindInfluence;

  // Version 4: per-component solver selection and opt-in AVBD settings.
  s << m_Solver;
  s << m_uiSolverIterations;
  s << m_fStretchStiffness;
  s << m_fBendStiffness;
  s << m_bEnableCollisions;
  s << m_uiCollisionLayer;
  s << m_fCollisionMargin;
  s << m_fFriction;
}

void plFakeRopeComponent::DeserializeComponent(plWorldReader& inout_stream)
{
  SUPER::DeserializeComponent(inout_stream);
  const plUInt32 uiVersion = inout_stream.GetComponentTypeVersion(GetStaticRTTI());
  auto& s = inout_stream.GetStream();

  s >> m_uiPieces;
  s >> m_fSlack;
  s >> m_fDamping;
  s >> m_RopeSim.m_bFirstNodeIsFixed;
  s >> m_RopeSim.m_bLastNodeIsFixed;

  if (uiVersion >= 3)
  {
    m_hAnchor1 = inout_stream.ReadGameObjectHandle();
  }

  m_hAnchor2 = inout_stream.ReadGameObjectHandle();

  if (uiVersion >= 2)
  {
    s >> m_fWindInfluence;
  }

  if (uiVersion >= 4)
  {
    s >> m_Solver;
    s >> m_uiSolverIterations;
    s >> m_fStretchStiffness;
    s >> m_fBendStiffness;
    s >> m_bEnableCollisions;
    s >> m_uiCollisionLayer;
    s >> m_fCollisionMargin;
    s >> m_fFriction;
  }
}

void plFakeRopeComponent::OnActivated()
{
  m_uiPreviewHash = 0;
  m_RopeSim.m_Nodes.Clear();
  m_RopeSim.m_NodeContacts.Clear();
  m_RopeSim.ResetAvbdState();
  m_RopeSim.m_fSegmentLength = -1.0f;

  m_uiCheckEquilibriumCounter = GetOwner()->GetStableRandomSeed() & 63;

  SendPreviewPose();
}

void plFakeRopeComponent::OnDeactivated()
{
  // tell the render components, that the rope is gone
  m_RopeSim.m_Nodes.Clear();
  m_RopeSim.m_NodeContacts.Clear();
  m_RopeSim.ResetAvbdState();
  SendCurrentPose();

  SUPER::OnDeactivated();
}

plResult plFakeRopeComponent::ConfigureRopeSimulator()
{
  if (!m_bIsDynamic)
    return PL_SUCCESS;

  if (!IsActiveAndInitialized())
    return PL_FAILURE;

  SyncSolverSettings();

  plGameObjectHandle hAnchor1 = m_hAnchor1;
  plGameObjectHandle hAnchor2 = m_hAnchor2;

  if (hAnchor1.IsInvalidated())
    hAnchor1 = GetOwner()->GetHandle();
  if (hAnchor2.IsInvalidated())
    hAnchor2 = GetOwner()->GetHandle();

  if (hAnchor1 == hAnchor2)
    return PL_FAILURE;

  plSimdVec4f anchor1;
  plSimdVec4f anchor2;

  plGameObject* pAnchor1 = nullptr;
  plGameObject* pAnchor2 = nullptr;

  if (!GetWorld()->TryGetObject(hAnchor1, pAnchor1))
  {
    // never set up so far
    if (m_RopeSim.m_Nodes.IsEmpty())
      return PL_FAILURE;

    if (m_RopeSim.m_bFirstNodeIsFixed)
    {
      anchor1 = m_RopeSim.m_Nodes[0].m_vPosition;
      m_RopeSim.m_bFirstNodeIsFixed = false;
      m_uiSleepCounter = 0;
    }
  }
  else
  {
    anchor1 = plSimdConversion::ToVec3(pAnchor1->GetGlobalPosition());
  }

  if (!GetWorld()->TryGetObject(hAnchor2, pAnchor2))
  {
    // never set up so far
    if (m_RopeSim.m_Nodes.IsEmpty())
      return PL_FAILURE;

    if (m_RopeSim.m_bLastNodeIsFixed)
    {
      anchor2 = m_RopeSim.m_Nodes.PeekBack().m_vPosition;
      m_RopeSim.m_bLastNodeIsFixed = false;
      m_uiSleepCounter = 0;
    }
  }
  else
  {
    anchor2 = plSimdConversion::ToVec3(pAnchor2->GetGlobalPosition());
  }

  // only early out, if we are not in edit mode
  m_bIsDynamic = !IsActiveAndSimulating() || (pAnchor1 != nullptr && pAnchor1->IsDynamic()) || (pAnchor2 != nullptr && pAnchor2->IsDynamic());

  m_RopeSim.m_fDampingFactor = plMath::Lerp(1.0f, 0.97f, m_fDamping);

  if (m_RopeSim.m_fSegmentLength < 0)
  {
    const float len = (anchor1 - anchor2).GetLength<3>();
    m_RopeSim.m_fSegmentLength = (len + len * m_fSlack) / m_uiPieces;
  }

  if (const plPhysicsWorldModuleInterface* pModule = GetWorld()->GetModuleReadOnly<plPhysicsWorldModuleInterface>())
  {
    if (m_RopeSim.m_vAcceleration != pModule->GetGravity())
    {
      m_uiSleepCounter = 0;
      m_RopeSim.m_vAcceleration = pModule->GetGravity();
    }
  }

  if (m_uiPieces < m_RopeSim.m_Nodes.GetCount())
  {
    m_uiSleepCounter = 0;
    m_RopeSim.m_Nodes.SetCount(m_uiPieces);
  }
  else if (m_uiPieces > m_RopeSim.m_Nodes.GetCount())
  {
    m_uiSleepCounter = 0;
    const plUInt32 uiOldNum = m_RopeSim.m_Nodes.GetCount();

    m_RopeSim.m_Nodes.SetCount(m_uiPieces);

    for (plUInt32 i = uiOldNum; i < m_uiPieces; ++i)
    {
      m_RopeSim.m_Nodes[i].m_vPosition = anchor1 + ((anchor2 - anchor1) * (float)i / (m_uiPieces - 1));
      m_RopeSim.m_Nodes[i].m_vPreviousPosition = m_RopeSim.m_Nodes[i].m_vPosition;
    }
  }

  if (!m_RopeSim.m_Nodes.IsEmpty())
  {
    if (m_RopeSim.m_bFirstNodeIsFixed)
    {
      if ((m_RopeSim.m_Nodes[0].m_vPosition != anchor1).AnySet<3>())
      {
        m_uiSleepCounter = 0;
        m_RopeSim.m_Nodes[0].m_vPosition = anchor1;
      }
    }

    if (m_RopeSim.m_bLastNodeIsFixed)
    {
      if ((m_RopeSim.m_Nodes.PeekBack().m_vPosition != anchor2).AnySet<3>())
      {
        m_uiSleepCounter = 0;
        m_RopeSim.m_Nodes.PeekBack().m_vPosition = anchor2;
      }
    }
  }

  return PL_SUCCESS;
}

void plFakeRopeComponent::UpdateCollisionsPreAsync()
{
  m_RopeSim.m_NodeContacts.Clear();

  if (const plAvbdParticleSolver* pAvbd = m_RopeSim.GetAvbdSolver())
  {
    pAvbd->DebugDraw(GetWorld());
  }

  if (!m_bEnableCollisions || plResolvePhysicsSimulatorSolver(m_Solver) != plPhysicsSimulatorSolver::AVBD)
    return;

  const plUInt32 uiNumNodes = m_RopeSim.m_Nodes.GetCount();
  if (uiNumNodes < 2 || GetOwner()->GetVisibilityState() == plVisibilityState::Invisible)
    return;

  const plPhysicsWorldModuleInterface* pPhysics = GetWorld()->GetModuleReadOnly<plPhysicsWorldModuleInterface>();
  if (pPhysics == nullptr)
    return;

  const float fMargin = plMath::Max(m_fCollisionMargin, 0.005f);

  plBoundingBox worldBox = plBoundingBox::MakeInvalid();
  for (const auto& n : m_RopeSim.m_Nodes)
  {
    worldBox.ExpandToInclude(plSimdConversion::ToVec3(n.m_vPosition));
  }

  if (!worldBox.IsValid())
    return;

  const plVec3 vExtents = worldBox.GetExtents() + plVec3((fMargin + 0.25f) * 2.0f);
  const plPhysicsQueryParameters params(m_uiCollisionLayer, plPhysicsShapeType::Static | plPhysicsShapeType::Dynamic | plPhysicsShapeType::Character);
  if (!pPhysics->OverlapTestBox(vExtents, worldBox.GetCenter(), plTransform::MakeIdentity(), params))
    return;

  plVec3 vGravityDir = pPhysics->GetGravity();
  vGravityDir.NormalizeIfNotZero(plVec3(0.0f, 0.0f, -1.0f)).IgnoreResult();
  const float fMinProbeDist = fMargin + 0.04f;

  const plUInt32 uiFirst = m_RopeSim.m_bFirstNodeIsFixed ? 1u : 0u;
  const plUInt32 uiEnd = m_RopeSim.m_bLastNodeIsFixed ? (uiNumNodes - 1u) : uiNumNodes;

  for (plUInt32 i = uiFirst; i < uiEnd; ++i)
  {
    const plVec3 vPrev = plSimdConversion::ToVec3(m_RopeSim.m_Nodes[i].m_vPreviousPosition);
    const plVec3 vCur = plSimdConversion::ToVec3(m_RopeSim.m_Nodes[i].m_vPosition);
    plVec3 vDir = vCur - vPrev;
    const float fDist = vDir.GetLength();
    if (fDist > 1.0e-4f)
    {
      vDir /= fDist;
    }
    else
    {
      vDir = vGravityDir;
    }

    const float fSweepDist = fDist + fMinProbeDist;
    plPhysicsCastResult hit;
    if (pPhysics->SweepTestSphere(hit, fMargin, vPrev - vDir * (fMargin * 0.5f), vDir, fSweepDist + fMargin * 0.5f, params))
    {
      plAvbdNodeContact& nc = m_RopeSim.m_NodeContacts.ExpandAndGetRef();
      nc.m_uiNodeIndex = i;
      nc.m_vPoint = hit.m_vPosition;
      nc.m_vNormal = hit.m_vNormal;
      nc.m_vNormal.NormalizeIfNotZero(plVec3(0.0f, 0.0f, 1.0f)).IgnoreResult();
      nc.m_fFriction = m_fFriction;
      m_uiSleepCounter = 0;
    }
  }
}

void plFakeRopeComponent::SendPreviewPose()
{
  if (!IsActiveAndInitialized() || IsActiveAndSimulating())
    return;

  plGameObject* pAnchor1 = nullptr;
  plGameObject* pAnchor2 = nullptr;
  if (!GetWorld()->TryGetObject(m_hAnchor1, pAnchor1))
    pAnchor1 = GetOwner();
  if (!GetWorld()->TryGetObject(m_hAnchor2, pAnchor2))
    pAnchor2 = GetOwner();

  if (pAnchor1 == pAnchor2)
    return;

  plUInt32 uiHash = 0;

  plVec3 pos = GetOwner()->GetGlobalPosition();
  uiHash = plHashingUtils::FastHash32(&pos, sizeof(plVec3), uiHash);

  pos = pAnchor1->GetGlobalPosition();
  uiHash = plHashingUtils::FastHash32(&pos, sizeof(plVec3), uiHash);

  pos = pAnchor2->GetGlobalPosition();
  uiHash = plHashingUtils::FastHash32(&pos, sizeof(plVec3), uiHash);

  uiHash = plHashingUtils::FastHash32(&m_fSlack, sizeof(float), uiHash);
  uiHash = plHashingUtils::FastHash32(&m_fDamping, sizeof(float), uiHash);
  uiHash = plHashingUtils::FastHash32(&m_uiPieces, sizeof(plUInt16), uiHash);
  const plUInt8 uiSolver = static_cast<plUInt8>(m_Solver.GetValue());
  uiHash = plHashingUtils::FastHash32(&uiSolver, sizeof(plUInt8), uiHash);
  uiHash = plHashingUtils::FastHash32(&m_fStretchStiffness, sizeof(float), uiHash);
  uiHash = plHashingUtils::FastHash32(&m_fBendStiffness, sizeof(float), uiHash);

  if (uiHash == m_uiPreviewHash)
    return;

  m_uiPreviewHash = uiHash;
  m_RopeSim.m_fSegmentLength = -1.0f;

  if (ConfigureRopeSimulator().Failed())
    return;

  m_RopeSim.SimulateTillEquilibrium(0.003f, 100);

  SendCurrentPose();
}

void plFakeRopeComponent::RuntimeUpdate()
{
  if (ConfigureRopeSimulator().Failed())
    return;

  SyncSolverSettings();

  plVec3 acc(0);

  if (const plPhysicsWorldModuleInterface* pModule = GetWorld()->GetModuleReadOnly<plPhysicsWorldModuleInterface>())
  {
    acc += pModule->GetGravity();
  }
  else
  {
    acc += plVec3(0, 0, -9.81f);
  }

  if (m_fWindInfluence > 0.0f)
  {
    if (const plWindWorldModuleInterface* pWind = GetWorld()->GetModuleReadOnly<plWindWorldModuleInterface>())
    {
      const plSimdVec4f ropeDir = m_RopeSim.m_Nodes.PeekBack().m_vPosition - m_RopeSim.m_Nodes[0].m_vPosition;

      plVec3 vWind = pWind->GetWindAt(plSimdConversion::ToVec3(m_RopeSim.m_Nodes.PeekBack().m_vPosition));
      vWind += pWind->GetWindAt(plSimdConversion::ToVec3(m_RopeSim.m_Nodes[0].m_vPosition));
      vWind *= 0.5f * m_fWindInfluence;

      acc += vWind;
      acc += pWind->ComputeWindFlutter(vWind, plSimdConversion::ToVec3(ropeDir), 0.5f, GetOwner()->GetStableRandomSeed());
    }
  }

  if (m_RopeSim.m_vAcceleration != acc)
  {
    m_RopeSim.m_vAcceleration = acc;
    m_uiSleepCounter = 0;
  }

  if (m_uiSleepCounter > 10)
    return;

  plVisibilityState visType = GetOwner()->GetVisibilityState();

  if (visType == plVisibilityState::Invisible)
    return;

  m_RopeSim.SimulateRope(GetWorld()->GetClock().GetTimeDiff());

  ++m_uiCheckEquilibriumCounter;
  if (m_uiCheckEquilibriumCounter > 64)
  {
    m_uiCheckEquilibriumCounter = 0;

    if (m_RopeSim.HasEquilibrium(0.01f))
    {
      ++m_uiSleepCounter;
    }
    else
    {
      m_uiSleepCounter = 0;
    }
  }

  SendCurrentPose();
}

void plFakeRopeComponent::SendCurrentPose()
{
  plMsgRopePoseUpdated poseMsg;

  plDynamicArray<plTransform> pieces(plFrameAllocator::GetCurrentAllocator());

  if (m_RopeSim.m_Nodes.GetCount() >= 2)
  {
    const plTransform tRoot = GetOwner()->GetGlobalTransform();

    pieces.SetCountUninitialized(m_RopeSim.m_Nodes.GetCount());

    plTransform tGlobal;
    tGlobal.m_vScale.Set(1);

    for (plUInt32 i = 0; i < pieces.GetCount() - 1; ++i)
    {
      const plSimdVec4f p0 = m_RopeSim.m_Nodes[i].m_vPosition;
      const plSimdVec4f p1 = m_RopeSim.m_Nodes[i + 1].m_vPosition;
      plSimdVec4f dir = p1 - p0;

      if (dir.IsZero<3>(0.0001f))
      {
        dir.Set(1, 0, 0, 0);
      }
      else
      {
        dir.Normalize<3>();
      }

      tGlobal.m_vPosition = plSimdConversion::ToVec3(p0);
      tGlobal.m_qRotation = plQuat::MakeShortestRotation(plVec3::MakeAxisX(), plSimdConversion::ToVec3(dir));

      pieces[i] = plTransform::MakeLocalTransform(tRoot, tGlobal);
    }

    {
      tGlobal.m_vPosition = plSimdConversion::ToVec3(m_RopeSim.m_Nodes.PeekBack().m_vPosition);
      // tGlobal.m_qRotation is the same as from the previous bone

      pieces.PeekBack() = plTransform::MakeLocalTransform(tRoot, tGlobal);
    }

    poseMsg.m_LinkTransforms = pieces;
  }

  GetOwner()->PostMessage(poseMsg, plTime::MakeZero(), plObjectMsgQueueType::AfterInitialized);
}

void plFakeRopeComponent::SetAnchor1Reference(const char* szReference)
{
  auto resolver = GetWorld()->GetGameObjectReferenceResolver();

  if (!resolver.IsValid())
    return;

  SetAnchor1(resolver(szReference, GetHandle(), "Anchor1"));
}

void plFakeRopeComponent::SetAnchor2Reference(const char* szReference)
{
  auto resolver = GetWorld()->GetGameObjectReferenceResolver();

  if (!resolver.IsValid())
    return;

  SetAnchor2(resolver(szReference, GetHandle(), "Anchor2"));
}

void plFakeRopeComponent::SetAnchor1(plGameObjectHandle hActor)
{
  m_hAnchor1 = hActor;
  m_bIsDynamic = true;
  m_uiSleepCounter = 0;
}

void plFakeRopeComponent::SetAnchor2(plGameObjectHandle hActor)
{
  m_hAnchor2 = hActor;
  m_bIsDynamic = true;
  m_uiSleepCounter = 0;
}

void plFakeRopeComponent::SetSlack(float fVal)
{
  m_fSlack = fVal;
  m_RopeSim.m_fSegmentLength = -1.0f;
  m_bIsDynamic = true;
  m_uiSleepCounter = 0;
}

void plFakeRopeComponent::SetAttachToAnchor1(bool bVal)
{
  m_RopeSim.m_bFirstNodeIsFixed = bVal;
  m_bIsDynamic = true;
  m_uiSleepCounter = 0;
}

void plFakeRopeComponent::SetAttachToAnchor2(bool bVal)
{
  m_RopeSim.m_bLastNodeIsFixed = bVal;
  m_bIsDynamic = true;
  m_uiSleepCounter = 0;
}

void plFakeRopeComponent::Cut(bool bDetachAnchor2)
{
  if (bDetachAnchor2)
  {
    SetAttachToAnchor2(false);
  }
  else
  {
    SetAttachToAnchor1(false);
  }
}

bool plFakeRopeComponent::GetAttachToAnchor1() const
{
  return m_RopeSim.m_bFirstNodeIsFixed;
}

bool plFakeRopeComponent::GetAttachToAnchor2() const
{
  return m_RopeSim.m_bLastNodeIsFixed;
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

plFakeRopeComponentManager::plFakeRopeComponentManager(plWorld* pWorld)
  : plComponentManager(pWorld)
{
}

plFakeRopeComponentManager::~plFakeRopeComponentManager() = default;

void plFakeRopeComponentManager::Initialize()
{
  SUPER::Initialize();

  {
    auto desc = PL_CREATE_MODULE_UPDATE_FUNCTION_DESC(plFakeRopeComponentManager::UpdateCollisionsPreAsync, this);
    desc.m_Phase = plWorldModule::UpdateFunctionDesc::Phase::PreAsync;
    desc.m_bOnlyUpdateWhenSimulating = true;

    this->RegisterUpdateFunction(desc);
  }

  {
    auto desc = PL_CREATE_MODULE_UPDATE_FUNCTION_DESC(plFakeRopeComponentManager::Update, this);
    desc.m_Phase = plWorldModule::UpdateFunctionDesc::Phase::Async;
    desc.m_bOnlyUpdateWhenSimulating = false;

    this->RegisterUpdateFunction(desc);
  }
}

void plFakeRopeComponentManager::UpdateCollisionsPreAsync(const plWorldModule::UpdateContext& context)
{
  if (!GetWorld()->GetWorldSimulationEnabled())
    return;

  for (auto it = this->m_ComponentStorage.GetIterator(context.m_uiFirstComponentIndex, context.m_uiComponentCount); it.IsValid(); ++it)
  {
    if (it->IsActiveAndInitialized())
    {
      it->UpdateCollisionsPreAsync();
    }
  }
}

void plFakeRopeComponentManager::Update(const plWorldModule::UpdateContext& context)
{
  if (!GetWorld()->GetWorldSimulationEnabled())
  {
    for (auto it = this->m_ComponentStorage.GetIterator(context.m_uiFirstComponentIndex, context.m_uiComponentCount); it.IsValid(); ++it)
    {
      if (it->IsActiveAndInitialized())
      {
        it->SendPreviewPose();
      }
    }

    return;
  }

  if (GetWorld()->GetWorldSimulationEnabled())
  {
    for (auto it = this->m_ComponentStorage.GetIterator(context.m_uiFirstComponentIndex, context.m_uiComponentCount); it.IsValid(); ++it)
    {
      if (it->IsActiveAndInitialized())
      {
        it->RuntimeUpdate();
      }
    }
  }
}
