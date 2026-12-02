// Switches a map zone to a second pair of colours a set time after the freeze ends, e.g. a line that is
// red while it must not be crossed and green once it may. Every client times it from the game mode's
// freeze-end moment, the same reading the zone uses for its own hide delay, so nothing goes over the
// network and a player who joins late sees the colour the clock calls for.

[ComponentEditorProps(category: "Zones", description: "Switches the zone's colours a set time after the freeze ends.")]
class TCWM_TimedZoneColorComponentClass : ScriptComponentClass
{
}

class TCWM_TimedZoneColorComponent : ScriptComponent
{
	[Attribute("1200", UIWidgets.EditBox, "Seconds after the freeze ends at which the colours switch.", category: "Zones")]
	protected float m_fDelaySeconds;

	[Attribute("0 0.502 0.125 0", UIWidgets.ColorPicker, "Fill colour after the switch.", category: "Zones")]
	protected ref Color m_FillColorAfter;

	[Attribute("0 0.502 0.125 1", UIWidgets.ColorPicker, "Outline colour after the switch.", category: "Zones")]
	protected ref Color m_OutlineColorAfter;

	protected static const int TICK_MS = 1000;

	protected LL_MapZoneComponent m_Zone;

	override void OnPostInit(IEntity owner)
	{
		super.OnPostInit(owner);

		// A dedicated server draws no map.
		if (!GetGame().InPlayMode() || RplSession.Mode() == RplMode.Dedicated)
			return;

		m_Zone = LL_MapZoneComponent.Cast(owner.FindComponent(LL_MapZoneComponent));
		if (!m_Zone)
			return;

		GetGame().GetCallqueue().CallLater(Tick, TICK_MS, true);
	}

	override void OnDelete(IEntity owner)
	{
		GetGame().GetCallqueue().Remove(Tick);

		super.OnDelete(owner);
	}

	protected void Tick()
	{
		// The countdown also reads 0 before the game starts, so the game phase is required too.
		LL_GameModeCoop coopMode = LL_GameModeCoop.Cast(GetGame().GetGameMode());
		if (!coopMode || coopMode.GetLobbyState() != SCR_EGameModeState.GAME || coopMode.GetFreezeTimeRemaining() > 0)
			return;

		if (coopMode.GetElapsedTime() - coopMode.GetFreezeEndedAt() < m_fDelaySeconds)
			return;

		GetGame().GetCallqueue().Remove(Tick);
		SwitchColors();
	}

	protected void SwitchColors()
	{
		CopyColor(m_FillColorAfter, m_Zone.GetFillColor());
		CopyColor(m_OutlineColorAfter, m_Zone.GetOutlineColor());

		// The zone reads its colours when the map opens, so a map open right now is redrawn.
		SCR_MapEntity mapEntity = SCR_MapEntity.GetMapInstance();
		if (mapEntity && mapEntity.IsOpen())
		{
			m_Zone.OnMapClose(null);
			m_Zone.OnMapOpen(null);
		}
	}

	protected void CopyColor(Color source, Color target)
	{
		if (!source || !target)
			return;

		target.SetR(source.R());
		target.SetG(source.G());
		target.SetB(source.B());
		target.SetA(source.A());
	}
}
