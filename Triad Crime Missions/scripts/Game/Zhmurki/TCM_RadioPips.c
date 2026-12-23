// The pips of the search radio, heard only by the player who carries it. The server sends the
// level, the pace is kept here.
modded class LL_LobbyPlayerComponent
{
	protected static const ResourceName TCM_PIP_PROJECT = "{69F1A2B3C4D50200}Sounds/Tracker/ll_tracker_sounds.acp";
	protected static const string TCM_PIP_EVENT = "LL_TRACKER_BEEP";

	protected int m_iTCM_RadioLevel;

	void TCM_SetRadioLevel_S(int level)
	{
		// Rpc never runs on the sender.
		if (GetGame().GetPlayerController() == GetOwner())
			TCM_ApplyRadioLevel(level);
		else
			Rpc(TCM_RpcDo_OwnerRadioLevel, level);
	}

	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void TCM_RpcDo_OwnerRadioLevel(int level)
	{
		TCM_ApplyRadioLevel(level);
	}

	protected void TCM_ApplyRadioLevel(int level)
	{
		m_iTCM_RadioLevel = level;
		GetGame().GetCallqueue().Remove(TCM_Pip);

		if (level <= 0)
			return;

		// Playing on a project that is not loaded yet swallows the first pip.
		AudioSystem.PlayEventInitialize(TCM_PIP_PROJECT);
		TCM_Pip();
	}

	protected void TCM_Pip()
	{
		IEntity carrier = SCR_PlayerController.GetLocalControlledEntity();
		if (carrier)
		{
			vector transform[4];
			Math3D.MatrixIdentity4(transform);
			transform[3] = carrier.GetOrigin() + "0 1.5 0";
			AudioSystem.PlayEvent(TCM_PIP_PROJECT, TCM_PIP_EVENT, transform);
		}

		GetGame().GetCallqueue().CallLater(TCM_Pip, TCM_GetPaceMs(m_iTCM_RadioLevel), false);
	}

	protected int TCM_GetPaceMs(int level)
	{
		switch (level)
		{
			case 1: return 2000;
			case 2: return 1300;
			case 3: return 800;
			case 4: return 400;
		}

		return 200;
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(TCM_Pip);

		super.OnDelete(owner);
	}
}
