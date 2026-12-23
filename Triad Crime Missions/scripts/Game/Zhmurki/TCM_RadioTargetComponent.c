// Marks the man the search radio points at. The finder keeps the list on the server; the one
// replicated flag hides the action on a man who is identified, for late joiners too.
class TCM_RadioTargetComponentClass : ScriptComponentClass
{
}

class TCM_RadioTargetComponent : ScriptComponent
{
	[RplProp()]
	protected bool m_bIdentified;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		TCM_RadioFinderComponent.RegisterTarget_S(owner);

		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.GetDamageManager(owner);
		if (damage)
			damage.GetOnDamageStateChanged().Insert(OnDamageState);
	}

	// The body is the goal of the episode until the end; the garbage system would take it away
	// minutes after the kill.
	protected void OnDamageState(EDamageState state)
	{
		if (state != EDamageState.DESTROYED)
			return;

		IEntity owner = GetOwner();
		if (!owner)
			return;

		SCR_GarbageSystem garbage = SCR_GarbageSystem.GetByEntityWorld(owner);
		if (garbage)
			garbage.UpdateBlacklist(owner, true);
	}

	bool IsIdentified()
	{
		return m_bIdentified;
	}

	void SetIdentified_S()
	{
		if (!Replication.IsServer() || m_bIdentified)
			return;

		m_bIdentified = true;
		Replication.BumpMe();
	}
}
