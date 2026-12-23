// The killers' house. On each client it is the usual return-to-zone countdown, limited to the
// killers. On the server it looks once a second at their bodies: before the game starts it stands
// them on their floor, afterwards it brings back a body that was thrown or pushed out of the
// house. It also keeps the count of identified killers. No replication of its own.
class TCM_KillersHouseComponentClass : LL_ZoneRestrictionComponentClass
{
}

class TCM_KillersHouseComponent : LL_ZoneRestrictionComponent
{
	[Attribute("0", UIWidgets.EditBox, "Yaw of the building (degrees). The entity itself stays unrotated because the map draws its points unrotated.", category: "Triad Crime Missions")]
	protected float m_fHouseYaw;

	[Attribute("25.7 22 5.95", UIWidgets.EditBox, "Half length, height and half depth (m) of the building, seen from this entity in the middle of its ground line.", category: "Triad Crime Missions")]
	protected vector m_vHouseSize;

	[Attribute("7.3", UIWidgets.EditBox, "Half depth (m) with the balconies.", category: "Triad Crime Missions")]
	protected float m_fBalconyDepth;

	[Attribute("3.5", UIWidgets.EditBox, "Height (m) above the ground from which the balconies count as inside.", category: "Triad Crime Missions")]
	protected float m_fBalconyFrom;

	[Attribute("", UIWidgets.Auto, "World positions the killers stand on until the game starts, one per killer.", category: "Triad Crime Missions")]
	protected ref array<vector> m_aStartPositions;

	[Attribute("1", UIWidgets.EditBox, "How many killers have to be identified.", category: "Triad Crime Missions")]
	protected int m_iTargets;

	[Attribute("", UIWidgets.EditBox, "Faction key of the side that may identify the killers.", category: "Triad Crime Missions")]
	protected FactionKey m_sIdentifyingFaction;

	[Attribute("", UIWidgets.EditBox, "Notice after every killer but the last. %1 = identified, %2 = all. Empty = no notice.", category: "Triad Crime Missions")]
	protected string m_sIdentifiedMessage;

	[Attribute("", UIWidgets.EditBox, "Notice after the last killer.", category: "Triad Crime Missions")]
	protected string m_sAllIdentifiedMessage;

	[Attribute("", UIWidgets.EditBox, "End of time: all killers dead, at least one not identified.", category: "Triad Crime Missions")]
	protected string m_sTimeUpGuarded;

	[Attribute("", UIWidgets.EditBox, "End of time: at least one killer alive.", category: "Triad Crime Missions")]
	protected string m_sTimeUpAlive;

	protected static const int CHECK_MS = 1000;
	protected static const float START_TOLERANCE = 0.8;
	protected static const float DEAD_ORIGIN_HEIGHT = 0.12;

	protected static TCM_KillersHouseComponent s_House;

	// Bodies can exist before the house does; filled on the server only.
	protected static ref array<IEntity> s_aBodies = {};
	protected static BaseWorld s_BodiesWorld;

	// Where each body was last seen inside; parallel to s_aBodies.
	protected static ref array<vector> s_aLastInside = {};

	// Whether that place was recorded lying dead; parallel to s_aBodies.
	protected static ref array<bool> s_aLaidInside = {};

	// By prefab, so a body replaced for the same slot is not counted twice.
	protected ref array<ResourceName> m_aIdentified = {};

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!GetGame().InPlayMode())
			return;

		s_House = this;
		if (!Replication.IsServer())
			return;

		if (!m_aStartPositions)
			m_aStartPositions = {};

		// Buildings of the terrain are not all there yet.
		GetGame().GetCallqueue().CallLater(ProtectBuilding_S, 5000, false);
		GetGame().GetCallqueue().CallLater(CheckBodies_S, CHECK_MS, true);
	}

	void ~TCM_KillersHouseComponent()
	{
		if (s_House == this)
			s_House = null;
	}

	override protected bool IsTarget(IEntity ent)
	{
		return TCM_KillerComponent.IsKiller(ent);
	}

	static void RegisterKiller_S(notnull IEntity body)
	{
		BaseWorld world = body.GetWorld();
		if (world != GetGame().GetWorld())
			return;

		// Statics survive a scenario restart.
		if (world != s_BodiesWorld)
		{
			s_aBodies.Clear();
			s_aLastInside.Clear();
			s_aLaidInside.Clear();
			s_BodiesWorld = world;
		}

		s_aBodies.Insert(body);
		s_aLastInside.Insert(vector.Zero);
		s_aLaidInside.Insert(false);
	}

	static bool IsIdentifyingFaction(FactionKey factionKey)
	{
		return s_House && factionKey == s_House.m_sIdentifyingFaction;
	}

	// The game gives a player who takes a slot late a new body; it must not look unidentified again.
	static bool IsPrefabIdentified_S(notnull IEntity body)
	{
		EntityPrefabData prefabData = body.GetPrefabData();
		return s_House && prefabData && s_House.m_aIdentified.Contains(prefabData.GetPrefabName());
	}

	// True when this killer counts now. The last one announces the result.
	static bool Identify_S(notnull IEntity body)
	{
		if (!s_House)
			return false;

		return s_House.CountIdentified_S(body);
	}

	protected bool CountIdentified_S(notnull IEntity body)
	{
		EntityPrefabData prefabData = body.GetPrefabData();
		if (!prefabData)
			return false;

		ResourceName prefab = prefabData.GetPrefabName();
		if (m_aIdentified.Contains(prefab))
			return false;

		m_aIdentified.Insert(prefab);

		string message = m_sAllIdentifiedMessage;
		if (m_aIdentified.Count() < m_iTargets)
			message = string.Format(m_sIdentifiedMessage, m_aIdentified.Count(), m_iTargets);

		LL_LobbyManager lobby = LL_LobbyManager.GetInstance();
		if (lobby && !message.IsEmpty())
			lobby.BroadcastAdminMessage_S(message);

		return true;
	}

	// The result when time runs out; empty in a mission without this house.
	static string GetTimeUpMessage_S()
	{
		if (!s_House)
			return "";

		return s_House.BuildTimeUpMessage_S();
	}

	protected string BuildTimeUpMessage_S()
	{
		if (m_aIdentified.Count() >= m_iTargets)
			return m_sAllIdentifiedMessage;

		foreach (IEntity body : s_aBodies)
		{
			if (body && TCM_KillerComponent.IsAlive(body))
				return m_sTimeUpAlive;
		}

		return m_sTimeUpGuarded;
	}

	// Under a collapsed building nobody could reach the bodies any more.
	protected void ProtectBuilding_S()
	{
		GetGame().GetWorld().QueryEntitiesBySphere(GetOwner().GetOrigin(), m_vHouseSize[0], ProtectSection_S);
	}

	protected bool ProtectSection_S(IEntity entity)
	{
		SCR_DestructibleBuildingComponent building = SCR_DestructibleBuildingComponent.Cast(entity.FindComponent(SCR_DestructibleBuildingComponent));
		if (!building)
			return true;

		vector local = ToHouse(entity.GetOrigin());
		if (Math.AbsFloat(local[0]) > m_vHouseSize[0] || Math.AbsFloat(local[2]) > m_vHouseSize[2])
			return true;

		building.EnableDamageHandling(false);
		Print(string.Format("[TCM] House section at %1 cannot be destroyed", entity.GetOrigin()), LogLevel.NORMAL);
		return true;
	}

	protected void CheckBodies_S()
	{
		LL_GameModeCoop gameMode = LL_GameModeCoop.GetInstance();
		if (!gameMode)
			return;

		for (int i = s_aBodies.Count() - 1; i >= 0; i--)
		{
			if (s_aBodies[i])
				continue;

			s_aBodies.Remove(i);
			s_aLastInside.Remove(i);
			s_aLaidInside.Remove(i);
		}

		bool started = gameMode.GetState() == SCR_EGameModeState.GAME;

		foreach (int i, IEntity body : s_aBodies)
		{
			if (!started)
			{
				StandAtStart_S(body, i);
				continue;
			}

			bool alive = TCM_KillerComponent.IsAlive(body);
			vector position = body.GetOrigin();
			if (IsInHouse(position))
			{
				s_aLastInside[i] = position;
				s_aLaidInside[i] = !alive;
				continue;
			}

			// A living killer in a player's hands is the business of that player's countdown.
			if (alive && GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(body) > 0)
				continue;

			vector back = s_aLastInside[i];
			if (back == vector.Zero)
				back = m_aStartPositions[i % m_aStartPositions.Count()];

			// A dead man's origin is in the middle of his body, a living man's between his feet.
			if (!alive && !s_aLaidInside[i])
				back[1] = back[1] + DEAD_ORIGIN_HEIGHT;

			if (Move_S(body, back))
				Print(string.Format("[TCM] Killer's body brought back from %1 to %2", position, back), LogLevel.NORMAL);
		}
	}

	// The squad spawns its men on the navmesh, which may be the yard. The body a player gets when
	// the game starts is created where this one stands.
	protected void StandAtStart_S(notnull IEntity body, int index)
	{
		if (index >= m_aStartPositions.Count())
			return;

		vector wanted = m_aStartPositions[index];
		s_aLastInside[index] = wanted;
		if (vector.Distance(body.GetOrigin(), wanted) > START_TOLERANCE)
			Move_S(body, wanted);
	}

	protected bool Move_S(notnull IEntity body, vector position)
	{
		ChimeraCharacter character = ChimeraCharacter.Cast(body);
		if (character)
		{
			// Moving a seated man would move the car; he is moved on the next look.
			CompartmentAccessComponent access = character.GetCompartmentAccessComponent();
			if (access && access.IsInCompartment())
			{
				access.GetOutVehicle(EGetOutType.TELEPORT, -1, ECloseDoorAfterActions.INVALID, false);
				return false;
			}
		}

		SCR_EditableEntityComponent editable = SCR_EditableEntityComponent.GetEditableEntity(body);
		if (!editable)
			return false;

		vector transform[4];
		body.GetWorldTransform(transform);
		transform[3] = position;
		editable.SetTransform(transform);
		return true;
	}

	protected vector ToHouse(vector position)
	{
		vector offset = position - GetOwner().GetOrigin();
		float yaw = m_fHouseYaw * Math.DEG2RAD;
		float cos = Math.Cos(yaw);
		float sin = Math.Sin(yaw);
		return Vector(offset[0] * cos - offset[2] * sin, offset[1], offset[0] * sin + offset[2] * cos);
	}

	protected bool IsInHouse(vector position)
	{
		vector local = ToHouse(position);
		if (Math.AbsFloat(local[0]) > m_vHouseSize[0] || local[1] < -1 || local[1] > m_vHouseSize[1])
			return false;

		float depth = m_vHouseSize[2];
		if (local[1] > m_fBalconyFrom)
			depth = m_fBalconyDepth;

		return Math.AbsFloat(local[2]) <= depth;
	}
}
