// The search radio: a radio of the searching side tuned to one frequency pips faster the closer
// its owner is to the target. The server measures once a second and sends a player only a change
// of the level, so a man who is not searching costs no traffic. It also keeps whether the target
// has been identified.
class TCM_RadioFinderComponentClass : ScriptComponentClass
{
}

class TCM_RadioFinderComponent : ScriptComponent
{
	[Attribute("51400", UIWidgets.EditBox, "Frequency (kHz) the radio has to be tuned to.", category: "Triad Crime Missions")]
	protected int m_iFrequency;

	[Attribute("", UIWidgets.EditBox, "Faction key of the side that searches and identifies.", category: "Triad Crime Missions")]
	protected FactionKey m_sSearchingFaction;

	[Attribute("", UIWidgets.Auto, "Distances (m), far to near. Each one the player comes under raises the level by one; the client knows a pace for five.", category: "Triad Crime Missions")]
	protected ref array<float> m_aDistances;

	[Attribute("", UIWidgets.EditBox, "Notice when the target is identified.", category: "Triad Crime Missions")]
	protected string m_sIdentifiedMessage;

	protected static const int CHECK_MS = 1000;

	protected static TCM_RadioFinderComponent s_Finder;

	// Bodies can exist before this entity does; filled on the server only.
	protected static ref array<IEntity> s_aTargets = {};
	protected static BaseWorld s_TargetsWorld;

	// Player id to the level his client was last told.
	protected ref map<int, int> m_mLevels = new map<int, int>();
	protected bool m_bIdentified;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!GetGame().InPlayMode())
			return;

		s_Finder = this;
		if (!m_aDistances)
			m_aDistances = {};

		if (Replication.IsServer())
			GetGame().GetCallqueue().CallLater(CheckPlayers_S, CHECK_MS, true);
	}

	void ~TCM_RadioFinderComponent()
	{
		if (s_Finder == this)
			s_Finder = null;
	}

	static void RegisterTarget_S(notnull IEntity body)
	{
		BaseWorld world = body.GetWorld();
		if (world != GetGame().GetWorld())
			return;

		// Statics survive a scenario restart.
		if (world != s_TargetsWorld)
		{
			s_aTargets.Clear();
			s_TargetsWorld = world;
		}

		s_aTargets.Insert(body);
	}

	static bool IsSearchingFaction(FactionKey factionKey)
	{
		return s_Finder && factionKey == s_Finder.m_sSearchingFaction;
	}

	static bool Identify_S()
	{
		if (!s_Finder || s_Finder.m_bIdentified)
			return false;

		s_Finder.m_bIdentified = true;

		LL_LobbyManager lobby = LL_LobbyManager.GetInstance();
		if (lobby)
			lobby.BroadcastAdminMessage_S(s_Finder.m_sIdentifiedMessage);

		return true;
	}

	// The result when time runs out after the target was identified; empty leaves the timer its own
	// message.
	static string GetTimeUpMessage_S()
	{
		if (s_Finder && s_Finder.m_bIdentified)
			return s_Finder.m_sIdentifiedMessage;

		return "";
	}

	protected void CheckPlayers_S()
	{
		LL_GameModeCoop gameMode = LL_GameModeCoop.GetInstance();
		if (!gameMode || gameMode.GetState() != SCR_EGameModeState.GAME)
			return;

		IEntity target = GetTarget_S();
		PlayerManager playerManager = GetGame().GetPlayerManager();

		array<int> players = {};
		playerManager.GetPlayers(players);
		foreach (int playerId : players)
		{
			SetLevel_S(playerId, MeasureLevel_S(playerManager.GetPlayerControlledEntity(playerId), target));
		}

		// A player who returns starts with a silent client.
		for (int i = m_mLevels.Count() - 1; i >= 0; i--)
		{
			if (!players.Contains(m_mLevels.GetKey(i)))
				m_mLevels.RemoveElement(i);
		}
	}

	// The newest body: when the game starts the lobby replaces the man who stood in the slot.
	protected IEntity GetTarget_S()
	{
		for (int i = s_aTargets.Count() - 1; i >= 0; i--)
		{
			if (s_aTargets[i])
				return s_aTargets[i];

			s_aTargets.Remove(i);
		}

		return null;
	}

	protected int MeasureLevel_S(IEntity searcher, IEntity target)
	{
		if (!searcher || !target)
			return 0;

		float distance = vector.Distance(searcher.GetOrigin(), target.GetOrigin());
		int level = 0;
		foreach (float limit : m_aDistances)
		{
			if (distance <= limit)
				level++;
		}

		if (level == 0 || !CanSearch(searcher))
			return 0;

		return level;
	}

	protected bool CanSearch(notnull IEntity searcher)
	{
		FactionAffiliationComponent affiliation = FactionAffiliationComponent.Cast(searcher.FindComponent(FactionAffiliationComponent));
		if (!affiliation || affiliation.GetAffiliatedFactionKey() != m_sSearchingFaction)
			return false;

		ChimeraCharacter character = ChimeraCharacter.Cast(searcher);
		if (!character || character.GetCharacterController().GetLifeState() != ECharacterLifeState.ALIVE)
			return false;

		return HasTunedRadio(searcher);
	}

	protected bool HasTunedRadio(notnull IEntity searcher)
	{
		SCR_GadgetManagerComponent gadgets = SCR_GadgetManagerComponent.GetGadgetManager(searcher);
		if (!gadgets)
			return false;

		array<SCR_GadgetComponent> radios = gadgets.GetGadgetsByType(EGadgetType.RADIO);
		if (!radios)
			return false;

		foreach (SCR_GadgetComponent gadget : radios)
		{
			if (!gadget)
				continue;

			BaseRadioComponent radio = BaseRadioComponent.Cast(gadget.GetOwner().FindComponent(BaseRadioComponent));
			if (!radio || !radio.IsPowered())
				continue;

			for (int i = radio.TransceiversCount() - 1; i >= 0; i--)
			{
				if (radio.GetTransceiver(i).GetFrequency() == m_iFrequency)
					return true;
			}
		}

		return false;
	}

	protected void SetLevel_S(int playerId, int level)
	{
		int last = 0;
		m_mLevels.Find(playerId, last);
		if (last == level)
			return;

		PlayerController controller = GetGame().GetPlayerManager().GetPlayerController(playerId);
		if (!controller)
			return;

		LL_LobbyPlayerComponent channel = LL_LobbyPlayerComponent.Cast(controller.FindComponent(LL_LobbyPlayerComponent));
		if (!channel)
			return;

		m_mLevels.Set(playerId, level);
		channel.TCM_SetRadioLevel_S(level);
	}
}
