/*
 * Copyright (c) 2018, Tomas Slusny <slusnucky@gmail.com>
 * Copyright (c) 2018, PandahRS <https://github.com/PandahRS>
 * Copyright (c) 2020, Brooklyn <https://github.com/Broooklyn>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice, this
 *    list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
package tubeclock;

import java.util.HashMap;
import java.util.Map;

/**
 * Names of places by map region: cities, bosses, raids, minigames and dungeons. The table is taken from RuneLite's
 * Discord plugin (net.runelite.client.plugins.discord.DiscordGameEventType, whose licence is above), which is not
 * public, so it is repeated here. A region is a 64 x 64 tile square: WorldPoint.getRegionID().
 */
final class Places
{
	static final class Place
	{
		/** C city, B boss, R raid, M minigame, D dungeon */
		final char kind;
		final String name;

		Place(char kind, String name)
		{
			this.kind = kind;
			this.name = name;
		}
	}

	private static final Map<Integer, Place> BY_REGION = new HashMap<>();

	private Places()
	{
	}

	/** The place a region belongs to, or null. */
	static Place at(int regionId)
	{
		return BY_REGION.get(regionId);
	}

	private static void put(char kind, String name, int... regions)
	{
		Place p = new Place(kind, name);
		for (int r : regions)
		{
			BY_REGION.putIfAbsent(r, p);
		}
	}

	static
	{
		put('B', "Abyssal Sire", 11851, 11850, 12363, 12362);
		put('B', "Araxxor", 14489);
		put('B', "Cerberus", 4883, 5140, 5395);
		put('B', "Commander Zilyana", 11602);
		put('B', "Corporeal Beast", 11842, 11844);
		put('B', "Dagannoth Kings", 11588, 11589);
		put('B', "Duke Sucellus", 12132);
		put('B', "General Graardor", 11347);
		put('B', "Giant Mole", 6993, 6992);
		put('B', "Grotesque Guardians", 6727);
		put('B', "Hespori", 5021);
		put('B', "Alchemical Hydra", 5536);
		put('B', "Kalphite Queen", 13972);
		put('B', "Kraken", 9116);
		put('B', "Kree'arra", 11346);
		put('B', "K'ril Tsutsaroth", 11603);
		put('B', "Nex", 11601);
		put('B', "Nightmare of Ashihama", 15515);
		put('B', "Phantom Muspah", 11330);
		put('B', "Sarachnis", 7322);
		put('B', "Skotizo", 9048);
		put('B', "Thermonuclear smoke devil", 9363, 9619);
		put('B', "Tempoross", 12076);
		put('B', "The Leviathan", 8291);
		put('B', "The Royal Titans", 11669);
		put('B', "The Whisperer", 10595);
		put('B', "Vardorvis", 4405);
		put('B', "Vorkath", 9023);
		put('B', "Wintertodt", 6462);
		put('B', "Yama", 6045);
		put('B', "Zalcano", 12126);
		put('B', "Zulrah", 9007);
		put('C', "Al Kharid", 13105, 13106);
		put('C', "Arceuus", 6458, 6459, 6460, 6714, 6715);
		put('C', "Ardougne", 9779, 9780, 10035, 10036, 10291, 10292, 10547, 10548);
		put('C', "Bandit Camp", 12590);
		put('C', "Barbarian Outpost", 10039);
		put('C', "Barbarian Village", 12341);
		put('C', "Bedabin Camp", 12591);
		put('C', "Brimhaven", 11057, 11058);
		put('C', "Burgh de Rott", 13874, 13873, 14130, 14129);
		put('C', "Burthorpe", 11319, 11575);
		put('C', "Cam Torum", 5525, 5780, 5781, 6037);
		put('C', "Canifis", 13878);
		put('C', "Catherby", 11317, 11318, 11061);
		put('C', "Civitas Illa Fortis", 6448, 6449, 6704, 6705, 6960, 6961);
		put('C', "Corsair Cove", 10028, 10284);
		put('C', "Darkmeyer", 14388, 14644);
		put('C', "Dorgesh-Kaan", 10835, 10834);
		put('C', "Draynor", 12338, 12339);
		put('C', "Edgeville", 12342);
		put('C', "Entrana", 11060, 11316);
		put('C', "Etceteria", 10300);
		put('C', "Falador", 11828, 11572, 11827, 12084);
		put('C', "Gu'Tanoth", 10031);
		put('C', "Gwenith", 8757);
		put('C', "Hosidius", 6710, 6711, 6712, 6455, 6456, 6966, 6967, 6968, 7221, 7223, 7224, 7478, 7479);
		put('C', "Jatizso", 9531);
		put('C', "Keldagrim", 11423, 11422, 11679, 11678);
		put('C', "Land's End", 5941);
		put('C', "Lassar Undercity", 9314, 9315, 9316, 9571, 9572, 9828, 10338, 10339, 10340, 10596, 10852);
		put('C', "Lletya", 9265, 11103);
		put('C', "Lovakengj", 5692, 5691, 5947, 6203, 6202, 5690, 5946);
		put('C', "Lumbridge", 12850);
		put('C', "Lunar Isle", 8253, 8252, 8509, 8508);
		put('C', "Meiyerditch", 14132, 14387, 14386, 14385);
		put('C', "Menaphos", 12843);
		put('C', "Miscellania", 10044);
		put('C', "Mor Ul Rek", 9808, 9807, 10064, 10063);
		put('C', "Mort'ton", 13875);
		put('C', "Mos Le'Harmless", 14637, 14638, 14639, 14894, 14895, 15151, 15406, 15407);
		put('C', "Mount Karuulm", 5179, 4923, 5180);
		put('C', "Mountain Camp", 11065);
		put('C', "Mynydd", 8501);
		put('C', "Nardah", 13613);
		put('C', "Neitiznot", 9275);
		put('C', "Port Piscarilius", 6969, 6971, 7227, 6970, 7225, 7226);
		put('C', "Piscatoris", 9273);
		put('C', "Pollnivneach", 13358);
		put('C', "Port Khazard", 10545);
		put('C', "Port Phasmatys", 14646);
		put('C', "Port Sarim", 12081, 12082);
		put('C', "Prifddinas", 8499, 8500, 8755, 8756, 9011, 9012, 9013, 12894, 12895, 13150, 13151);
		put('C', "Rellekka", 10297, 10553);
		put('C', "Rimmington", 11826, 11570);
		put('C', "Seers' Village", 10806);
		put('C', "Shayzien", 5944, 5943, 6200, 6199, 5686, 5687, 5688, 5689, 5945);
		put('C', "Shilo Village", 11310);
		put('C', "Slepe", 14643, 14899, 14900, 14901);
		put('C', "Sophanem", 13099);
		put('C', "Tai Bwo Wannai", 11056, 11055);
		put('C', "Taverley", 11574, 11573);
		put('C', "Tree Gnome Stronghold", 9525, 9526, 9782, 9781);
		put('C', "Tree Gnome Village", 10033);
		put('C', "Troll Stronghold", 11321, 11421);
		put('C', "Uzer", 13872);
		put('C', "Uzer Oasis", 13871);
		put('C', "Varrock", 12596, 12597, 12852, 12853, 12854, 13108, 13109, 13110);
		put('C', "Ver Sinhaza", 14642);
		put('C', "Void Knights' Outpost", 10537);
		put('C', "Weiss", 11325, 11581);
		put('C', "Witchaven", 10803);
		put('C', "Yanille", 10288, 10032);
		put('C', "Zanaris", 9285, 9541, 9540, 9797);
		put('C', "Zul-Andra", 8495, 8751);
		put('D', "Abandoned Mine", 13618, 13718, 11079, 11078, 11077, 10823, 10822, 10821);
		put('D', "Ah Za Rhoon", 11666);
		put('D', "Ancient Cavern", 6483, 6995);
		put('D', "Ape Atoll Dungeon", 11150, 10894);
		put('D', "Ape Atoll Banana Plantation", 10895);
		put('D', "West Ardougne Basement", 10135);
		put('D', "Ardougne Sewers", 10134, 10136, 10391, 10647);
		put('D', "Asgarnian Ice Caves", 11925, 12181);
		put('D', "Tomb of Bervirius", 11154);
		put('D', "Brimhaven Dungeon", 10901, 10900, 10899, 10645, 10644, 10643);
		put('D', "Brine Rat Cavern", 10910);
		put('D', "Catacombs of Kourend", 6557, 6556, 6813, 6812);
		put('D', "Champions' Challenge", 12696);
		put('D', "Chaos Druid Tower", 10392);
		put('D', "Chasm of Fire", 5789);
		put('D', "Chasm of Tears", 12948);
		put('D', "Chinchompa Hunting Ground", 10129);
		put('D', "Civitas illa Fortis Underground", 6549, 6804, 6805);
		put('D', "Clock Tower Basement", 10390);
		put('D', "Corsair Cove Dungeon", 8076, 8332);
		put('D', "Crabclaw Caves", 6553, 6809);
		put('D', "Crandor Dungeon", 11414);
		put('D', "Crash Site Cavern", 8280, 8536);
		put('D', "Crumbling Tower", 7827);
		put('D', "Daeyalt Essence Mine", 14744);
		put('D', "Digsite Dungeon", 13464, 13465);
		put('D', "Dorgesh-Kaan South Dungeon", 10833);
		put('D', "Dorgeshuun Mines", 12950, 13206);
		put('D', "Draynor Sewers", 12439, 12438);
		put('D', "Dwarven Mines", 12185, 12184, 12183);
		put('D', "Eagles' Peak Dungeon", 8013);
		put('D', "Ectofuntus", 14746);
		put('D', "Edgeville Dungeon", 12441, 12442, 12443, 12698);
		put('D', "Elemental Workshop", 10906, 7760);
		put('D', "Elven rabbit cave", 13252);
		put('D', "Enakhra's Temple", 12423);
		put('D', "Evil Chicken's Lair", 9796);
		put('D', "Experiment Cave", 14235, 13979);
		put('D', "Ferox Enclave Dungeon", 12700);
		put('D', "Forthos Dungeon", 7323);
		put('D', "Fremennik Slayer Dungeon", 10907, 10908, 11164);
		put('D', "Glarial's Tomb", 10137);
		put('D', "Goblin Cave", 10393);
		put('D', "Grand Tree Tunnels", 9882);
		put('D', "H.A.M. Hideout", 12694);
		put('D', "H.A.M. Store room", 10321);
		put('D', "Heroes' Guild Mine", 11674);
		put('D', "Iorwerth Dungeon", 12737, 12738, 12993, 12994);
		put('D', "Isle of Souls Dungeon", 8593);
		put('D', "Jatizso Mines", 9631);
		put('D', "Jiggig Burial Tomb", 9875, 9874);
		put('D', "Jogre Dungeon", 11412);
		put('D', "Karamja Dungeon", 11413);
		put('D', "Karuulm Slayer Dungeon", 5280, 5279, 5023, 5535, 5022, 4766, 4510, 4511, 4767, 4768, 4512);
		put('D', "KGP Headquarters", 10658);
		put('D', "Kruk's Dungeon", 9358, 9359, 9360, 9615, 9616, 9871, 10125, 10126, 10127, 10128, 10381, 10382, 10383, 10384, 10637, 10638, 10639, 10640);
		put('D', "Legends' Guild Dungeon", 10904);
		put('D', "Lighthouse", 10140);
		put('D', "Lizardman Caves", 5275);
		put('D', "Lizardman Temple", 5277);
		put('D', "Lumbridge Swamp Caves", 12693, 12949);
		put('D', "Lunar Isle Mine", 9377);
		put('D', "Maniacal Monkey Hunter Area", 11662);
		put('D', "Meiyerditch Mine", 9544);
		put('D', "Miscellania Dungeon", 10144, 10400);
		put('D', "Mogre Camp", 11924);
		put('D', "Mos Le'Harmless Caves", 14994, 14995, 15251);
		put('D', "Motherlode Mine", 14679, 14680, 14681, 14935, 14936, 14937, 15191, 15192, 15193);
		put('D', "Mourner Tunnels", 7752, 8008);
		put('D', "Mouse Hole", 9046);
		put('D', "Meiyerditch Laboratories", 14232, 14233, 14487, 14488);
		put('D', "Myreque Hideout", 13721, 13974, 13977, 13978);
		put('D', "Myths' Guild Dungeon", 7564, 7820, 7821);
		put('D', "Observatory Dungeon", 9362);
		put('D', "Ogre Enclave", 10387);
		put('D', "Ourania Cave", 12119);
		put('D', "Quidamortem Cave", 4763);
		put('D', "Rashiliyta's Tomb", 11668);
		put('D', "Ruins of Camdozaal", 11609, 11610, 11611, 11865, 11866, 11867, 12121, 12122, 12123);
		put('D', "Salt Mine", 11425);
		put('D', "Saradomin Shrine (Paterdomus)", 13722);
		put('D', "Shade Catacombs", 13975);
		put('D', "Shadow Dungeon", 10575, 10831);
		put('D', "Shayzien Crypts", 6043);
		put('D', "Sisterhood Sanctuary", 14999, 15000, 15001, 15255, 15256, 15257, 15511, 15512, 15513);
		put('D', "Smoke Dungeon", 12946, 13202);
		put('D', "Sophanem Dungeon", 13200);
		put('D', "Sourhog Cave", 12695);
		put('D', "Stronghold of Security", 7505, 8017, 8530, 9297);
		put('D', "Stronghold Slayer Cave", 9624, 9625, 9880, 9881);
		put('D', "Tarn's Lair", 12616, 12615);
		put('D', "Taverley Dungeon", 11416, 11417, 11671, 11672, 11673, 11928, 11929);
		put('D', "Temple of Ikov", 10649, 10905, 10650);
		put('D', "Temple of Light", 7496);
		put('D', "Temple of Marimbo", 11151);
		put('D', "The Burrow", 6291);
		put('D', "The Warrens", 7070, 7326);
		put('D', "Dungeon of Tolna", 13209);
		put('D', "Tower of Life Basement", 12100);
		put('D', "Trahaearn Mine", 13250);
		put('D', "Tunnel of Chaos", 12625);
		put('D', "Underground Pass", 9369, 9370);
		put('D', "Varrock Sewers", 12954, 13210);
		put('D', "Viyeldi Caves", 9545, 11153);
		put('D', "Warriors' Guild Basement", 11675);
		put('D', "Water Ravine", 13461);
		put('D', "Waterbirth Dungeon", 9886, 10142, 7492, 7748);
		put('D', "Waterfall Dungeon", 10394);
		put('D', "Werewolf Agility Course", 14234);
		put('D', "White Wolf Mountain Caves", 11418, 11419);
		put('D', "Witchhaven Shrine Dungeon", 10903);
		put('D', "Wizards' Tower Basement", 12437);
		put('D', "Woodcutting Guild Dungeon", 6298);
		put('D', "Wyvern Cave", 14495, 14496);
		put('D', "Yanille Agility Dungeon", 10388);
		put('M', "Ardougne Rat Pits", 10646);
		put('M', "Barbarian Assault", 7508, 7509, 10322);
		put('M', "Barrows", 14131, 14231);
		put('M', "Blast Furnace", 7757);
		put('M', "Brimhaven Agility Arena", 11157);
		put('M', "Burthorpe Games Room", 8781);
		put('M', "Castle Wars", 9520, 9620);
		put('M', "Clan Wars", 12621, 12622, 12623, 13130, 13131, 13133, 13134, 13135, 13386, 13387, 13390, 13641, 13642, 13643, 13644, 13645, 13646, 13647, 13899, 13900, 14155, 14156);
		put('M', "Emir's Arena", 13362, 13363);
		put('M', "Fishing Trawler", 7499);
		put('M', "Fortis Colosseum", 7216);
		put('M', "Fortis Colosseum Lobby", 7316);
		put('M', "The Gauntlet", 12127, 7512);
		put('M', "Corrupted Gauntlet", 7768);
		put('M', "Giants' Foundry", 13491);
		put('M', "Guardians of the Rift", 14484);
		put('M', "Hallowed Sepulchre", 8797, 9051, 9052, 9053, 9054, 9309, 9563, 9565, 9821, 10074, 10075, 10077);
		put('M', "The Inferno", 9043);
		put('M', "Keldagrim Rat Pits", 7753);
		put('M', "LMS - Deserted Island", 13658, 13659, 13660, 13914, 13915, 13916);
		put('M', "LMS - Wild Varrock", 13918, 13919, 13920, 14174, 14175, 14176, 14430, 14431, 14432);
		put('M', "Mage Training Arena", 13462, 13463);
		put('M', "Nightmare Zone", 9033);
		put('M', "Pest Control", 10536);
		put('M', "Port Sarim Rat Pits", 11926);
		put('M', "Pyramid Plunder", 7749);
		put('M', "Rogues' Den", 11854, 11855, 12109, 12110, 12111);
		put('M', "Sorceress's Garden", 11605);
		put('M', "Soul Wars", 8493, 8748, 8749, 9005);
		put('M', "Temple Trekking", 8014, 8270, 8256, 8782, 9038, 9294, 9550, 9806);
		put('M', "Tithe Farm", 7222);
		put('M', "Trouble Brewing", 15150);
		put('M', "Tzhaar Fight Caves", 9551);
		put('M', "Tzhaar Fight Pits", 9552);
		put('M', "Varrock Rat Pits", 11599);
		put('M', "Volcanic Mine", 15263, 15262);
		put('R', "Chambers of Xeric", 12889, 13136, 13137, 13138, 13139, 13140, 13141, 13145, 13393, 13394, 13395, 13396, 13397, 13401);
		put('R', "Theatre of Blood", 12611, 12612, 12613, 12867, 12869, 13122, 13123, 13125, 13379);
		put('R', "Tombs of Amascut", 14160, 14162, 14164, 14674, 14676, 15184, 15186, 15188, 15696, 15698, 15700);
		put('R', "The Fractured Archive", 16214, 16726, 16215, 16727, 16216, 16728, 16472, 16474);
		put('R', "Jaltevas Pyramid", 13454);
		put('R', "Osmumten's Burial Chamber", 14672);
	}
}
