// The searching side holds this action at the wanted man, alive or dead. The server decides.
class TCM_IdentifyTargetAction : ScriptedUserAction
{
	override bool CanBeShownScript(IEntity user)
	{
		if (!user || user == GetOwner())
			return false;

		TCM_RadioTargetComponent target = GetTarget();
		if (!target || target.IsIdentified())
			return false;

		FactionAffiliationComponent affiliation = FactionAffiliationComponent.Cast(user.FindComponent(FactionAffiliationComponent));
		return affiliation && TCM_RadioFinderComponent.IsSearchingFaction(affiliation.GetAffiliatedFactionKey());
	}

	override bool CanBePerformedScript(IEntity user)
	{
		return CanBeShownScript(user);
	}

	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		if (!Replication.IsServer() || !CanBeShownScript(pUserEntity))
			return;

		if (!TCM_RadioFinderComponent.Identify_S())
			return;

		GetTarget().SetIdentified_S();

		int playerId = GetGame().GetPlayerManager().GetPlayerIdFromControlledEntity(pUserEntity);
		Print(string.Format("[TCM] Target identified by player %1 (%2)", playerId, GetGame().GetPlayerManager().GetPlayerName(playerId)), LogLevel.NORMAL);
	}

	protected TCM_RadioTargetComponent GetTarget()
	{
		return TCM_RadioTargetComponent.Cast(GetOwner().FindComponent(TCM_RadioTargetComponent));
	}
}
