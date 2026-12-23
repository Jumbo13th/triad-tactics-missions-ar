// The identifying side holds this action at a killer, alive or dead. The server decides and counts.
// Switching the action off on the server does not reach the clients, so the killer's own replicated
// flag hides it.
class TCM_IdentifyKillerAction : ScriptedUserAction
{
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || user == GetOwner() || TCM_KillerComponent.IsIdentified(GetOwner()))
			return false;

		// The killers know each other: one of them would end the episode in the first minute.
		if (TCM_KillerComponent.IsKiller(user))
			return false;

		FactionAffiliationComponent affiliation = FactionAffiliationComponent.Cast(user.FindComponent(FactionAffiliationComponent));
		return affiliation && TCM_KillersHouseComponent.IsIdentifyingFaction(affiliation.GetAffiliatedFactionKey());
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !CanBeShownScript(pUserEntity))
			return;

		if (!TCM_KillersHouseComponent.Identify_S(pOwnerEntity))
			return;

		TCM_KillerComponent.Cast(pOwnerEntity.FindComponent(TCM_KillerComponent)).SetIdentified_S();

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pUserEntity);
		Print(string.Format("[TCM] Killer identified by player %1 (%2)", playerId, GetGame().GetPlayerManager().GetPlayerName(playerId)), LogLevel.NORMAL);
	}
}
