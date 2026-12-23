// Who wins at the end of time depends on the episode's own goal: the killers or the man with the
// radio. The timer itself stays the lobby's own, so the spectators' clock and the session save keep
// working.
modded class LL_TriggerMissionEndTimer
{
	override protected void Fire()
	{
		string message = TCM_KillersHouseComponent.GetTimeUpMessage_S();
		if (message == "")
			message = TCM_RadioFinderComponent.GetTimeUpMessage_S();

		if (message != "")
			m_sMessage = message;

		super.Fire();
	}
}
