/*
	The season mod draws the main concrete road, the narrow yard road and the dirt track with its own pictures, so
	the winter road pictures of this addon never reach these three. The other two roads get our pictures, but the
	game cuts their edge hard, and the snow of the road ends in a line. All five are made again here with our
	pictures and a soft edge. Surface properties stay those of the vanilla road: tyres and steps behave as before.
*/
class TCM_WinterRoads
{
	protected static const string VANILLA = "Assets/Structures/Infrastructure/Roads/Data/";
	protected static const string WINTER = "Assets/Structures/Infrastructure/Roads/Winter/";
	protected static const ResourceName CONCRETE = "{1A05231C3FD1627A}Common/Materials/Game/concrete.gamemat";
	protected static const ResourceName DIRT = "{7C49B6F04E7320A3}Common/Materials/Game/dirt_road.gamemat";

	// a road drawn with a material that nobody holds any more crashes the game: kept until the world closes
	protected static ref array<ref Material> s_aRoads = {};

	//------------------------------------------------------------------------------------------------
	static void Apply()
	{
		string color = "{6B34A1C05D3E9F11}" + WINTER + "TCM_Road_Winter_Main_BCR.edds";
		string normal = "{6B34A1C1A27B4C92}" + WINTER + "TCM_Road_Winter_Main_NMO.edds";
		Make("{D9B5A8721C0BC52D}" + VANILLA + "Road_Concrete_USSR_01_Dashline.emat", "MatPBRRoad", 4, color, normal, "{DCE008F8D6F0AF9A}" + VANILLA + "Road_Concrete_USSR_01_A.edds", CONCRETE);
		Make("{0F5F8A67F321916B}" + VANILLA + "Road_Concrete_USSR_01_Dashline_End.emat", "MatPBRRoadEnd", 4, color, normal, "{ECD362FCE09C793B}" + VANILLA + "Road_Concrete_USSR_01_End_A.edds", CONCRETE);

		color = "{5D292800B73B1B0E}" + VANILLA + "Road_Concrete_USSR_02_BCR.edds";
		normal = "{65F193926E4C4990}" + VANILLA + "Road_Concrete_USSR_02_NMO.edds";
		Make("{4B94AEDC2E5F9ABC}" + VANILLA + "Road_Concrete_USSR_02.emat", "MatPBRRoad", 3, color, normal, "{2605FF0456927DA2}" + VANILLA + "Road_Concrete_USSR_02_A.edds", CONCRETE);
		Make("{DE0EFF79D697824F}" + VANILLA + "Road_Concrete_USSR_02_End.emat", "MatPBRRoadEnd", 1, color, normal, "{1F1BCB5D43F6EB5B}" + VANILLA + "Road_Concrete_USSR_02_End_A.edds", CONCRETE);

		color = "{6B34A1C2E815D037}" + WINTER + "TCM_Road_Winter_Narrow_BCR.edds";
		normal = "{6B34A1C37F609BA4}" + WINTER + "TCM_Road_Winter_Narrow_NMO.edds";
		Make("{2CDBEA3F1AC17439}" + VANILLA + "Road_Concrete_USSR_01_narrow.emat", "MatPBRRoad", 2, color, normal, "{59BE1E5A4D26B21D}" + VANILLA + "Road_Concrete_USSR_01_narrow_A.edds", CONCRETE);
		Make("{5D75888A87F0E0D5}" + VANILLA + "Road_Concrete_USSR_01_narrow_End.emat", "MatPBRRoadEnd", 1, color, normal, "{C2F34A698247FB5E}" + VANILLA + "Road_Concrete_USSR_01_narrow_End_A.edds", CONCRETE);

		color = "{56BF033FB432F292}" + VANILLA + "Road_Dirt_01_BCR.edds";
		normal = "{6E67B8AD6D45A00C}" + VANILLA + "Road_Dirt_01_NMO.edds";
		Make("{EB99D6F378E9EC5F}" + VANILLA + "Road_Dirt_01.emat", "MatPBRRoad", 1, color, normal, "{6B34A1C4B5D21E63}" + WINTER + "TCM_Road_Winter_Dirt_A.edds", DIRT);
		Make("{BB3A8C267990CB1E}" + VANILLA + "Road_Dirt_01_End.emat", "MatPBRRoadEnd", 1, color, normal, "{6B34A1C5E04C87F2}" + WINTER + "TCM_Road_Winter_Dirt_End_A.edds", DIRT);

		color = "{164F221A022E70D5}" + VANILLA + "Road_Dirt_02_BCR.edds";
		normal = "{2E979988DB59224B}" + VANILLA + "Road_Dirt_02_NMO.edds";
		Make("{E7BDA18252D3873F}" + VANILLA + "Road_Dirt_02.emat", "MatPBRRoad", 0, color, normal, "{E073C53523EFB026}" + VANILLA + "Road_Dirt_02_A.edds", DIRT);
		Make("{35AEA4C4B9582669}" + VANILLA + "Road_Dirt_02_End.emat", "MatPBRRoadEnd", 0, color, normal, "{57FEE60FFC7C7E4A}" + VANILLA + "Road_Dirt_02_End_A.edds", DIRT);

		Print("[TCM] winter roads: " + s_aRoads.Count().ToString() + " materials", LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	static void Reset()
	{
		s_aRoads.Clear();
	}

	//------------------------------------------------------------------------------------------------
	protected static void Make(ResourceName road, string materialClass, int sortBias, string color, string normal, string opacity, ResourceName surface)
	{
		map<string, string> params = new map<string, string>();
		params.Set("Color", "1 1 1 1");
		params.Set("SortBias", sortBias.ToString());
		params.Set("SurfaceProperties", surface);
		params.Set("AlphaTest", "0.02");
		params.Set("BlendMode", "AlphaBlend");
		params.Set("BCRMap", color);
		params.Set("NMOMap", normal);
		params.Set("OpacityMap", opacity);
		params.Set("NumVersions", "2");

		Material material = Material.Create(road, materialClass, params);
		if (material)
			s_aRoads.Insert(material);
		else
			Print("[TCM] winter road not made: " + road, LogLevel.WARNING);
	}
}

modded class PLG_FourSeasons_SeasonController
{
	//------------------------------------------------------------------------------------------------
	// the season mod has just bound its own roads; the last one to write wins
	override protected void ApplyOnce()
	{
		super.ApplyOnce();
		if (m_iSeason == PLG_FourSeasons_Season.WINTER && !System.IsConsoleApp())
			TCM_WinterRoads.Apply();
	}
}

modded class ArmaReforgerScripted
{
	//------------------------------------------------------------------------------------------------
	override protected void OnBeforeWorldCleanup()
	{
		TCM_WinterRoads.Reset();
		super.OnBeforeWorldCleanup();
	}
}
