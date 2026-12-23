// Marks a killer who has to be identified. The house keeps the count on the server; the one
// replicated flag hides the action on a killer who is already identified, for late joiners too.
class TCM_KillerComponentClass : ScriptComponentClass
{
}

class TCM_KillerComponent : ScriptComponent
{
	[RplProp()]
	protected bool m_bIdentified;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		if (!GetGame().InPlayMode() || !Replication.IsServer())
			return;

		TCM_KillersHouseComponent.RegisterKiller_S(owner);
		m_bIdentified = TCM_KillersHouseComponent.IsPrefabIdentified_S(owner);

		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.GetDamageManager(owner);
		if (damage)
			damage.GetOnDamageStateChanged().Insert(OnDamageState);
	}

	// The body is the goal of both sides for the whole episode; the garbage system would take it
	// away minutes after the kill.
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

	void SetIdentified_S()
	{
		if (!Replication.IsServer() || m_bIdentified)
			return;

		m_bIdentified = true;
		Replication.BumpMe();
	}

	static bool IsIdentified(IEntity entity)
	{
		TCM_KillerComponent killer = TCM_KillerComponent.Cast(entity.FindComponent(TCM_KillerComponent));
		return killer && killer.m_bIdentified;
	}

	static bool IsKiller(IEntity entity)
	{
		return entity && entity.FindComponent(TCM_KillerComponent) != null;
	}

	static bool IsAlive(IEntity entity)
	{
		SCR_DamageManagerComponent damage = SCR_DamageManagerComponent.GetDamageManager(entity);
		return damage && damage.GetState() != EDamageState.DESTROYED;
	}
}
