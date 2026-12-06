package tubeclock;

import net.runelite.client.config.Config;
import net.runelite.client.config.ConfigGroup;
import net.runelite.client.config.ConfigItem;
import net.runelite.client.config.ConfigSection;
import net.runelite.client.config.Range;
import net.runelite.client.config.Units;

/**
 * How the game shows on the clock. The plugin decides what to report, and sends the few values the clock needs
 * (O S ...) each time the clock is found.
 *
 * The clock's own settings (brightness, colour, zone ...) are not here but in the plugin's side panel (ClockPanel),
 * which reads them from the clock: a setting kept here would be a second copy that RuneLite pushes onto the clock
 * whenever a profile is switched.
 */
@ConfigGroup(TubeClockConfig.GROUP)
public interface TubeClockConfig extends Config
{
	String GROUP = "tubeclock";

	/** The number on the tubes while training. The order is the clock's (O S view n). */
	enum TrackerView
	{
		XP_TO_NEXT_LEVEL("XP to next level"),
		TOTAL_XP("Total XP"),
		XP_TO_99("XP to 99"),
		XP_PER_HOUR("XP an hour"),
		TIME_TO_LEVEL("Time to level"),
		XP_GAINED("XP gained"),
		SLAYER_TASK("Slayer kills left"),
		LOGOUT_TIMER("Logout timer");

		private final String label;

		TrackerView(String label)
		{
			this.label = label;
		}

		@Override
		public String toString()
		{
			return label;
		}
	}

	// ------------------------------------------------------------------ tracker
	@ConfigSection(name = "XP tracker", description = "The number that comes up with XP drops.", position = 10)
	String TRACKER = "tracker";

	@ConfigItem(keyName = "trackerView", name = "Number shown", description = "What the tubes show while training: the XP left to the next level counting down, the total XP counting up, or another. DOWN on the clock steps through them all.", section = TRACKER, position = 11)
	default TrackerView trackerView()
	{
		return TrackerView.XP_TO_NEXT_LEVEL;
	}

	@Range(min = 5, max = 3600)
	@Units(Units.SECONDS)
	@ConfigItem(keyName = "trackSeconds", name = "Stays for", description = "How long after the last XP drop the tracker gives the tubes back to the clock.", section = TRACKER, position = 12)
	default int trackSeconds()
	{
		return 120;
	}

	@Range(min = 0, max = 99)
	@ConfigItem(keyName = "fireworksFrom", name = "Fireworks from level", description = "Level-ups from this level on get fireworks. 0 = never.", section = TRACKER, position = 13)
	default int fireworksFrom()
	{
		return 50;
	}

	@Range(min = 100, max = 600)
	@Units(Units.MILLISECONDS)
	@ConfigItem(keyName = "scrollMs", name = "Scrolling speed", description = "Long texts stand still for a second, then move one tube every this many milliseconds.", section = TRACKER, position = 14)
	default int scrollMs()
	{
		return 250;
	}

	// ------------------------------------------------------------------ alerts
	@ConfigSection(name = "Alerts", description = "What the lights and tubes warn about.", position = 20, closedByDefault = true)
	String ALERTS = "alerts";

	@Range(min = 0, max = 600)
	@Units(Units.SECONDS)
	@ConfigItem(keyName = "idleDelay", name = "Idle after", description = "The lights blink amber once the character has stopped training or fighting for this long (and for longer than the usual gap between its XP drops). Walking away cancels it. 0 = never.", section = ALERTS, position = 21)
	default int idleDelay()
	{
		return 5;
	}

	@ConfigItem(keyName = "idleTexts", name = "Idle lines", description = "Now and then \"Nothing interesting happens\" after a minute idle; \"0 PER HR\" after five.", section = ALERTS, position = 22)
	default boolean idleTexts()
	{
		return true;
	}

	@Range(min = 0, max = 99)
	@Units(Units.SECONDS)
	@ConfigItem(keyName = "logoutWarning", name = "Logout warning", description = "This long before the game logs an idle player out the lights blink; the last 30 seconds the tubes count down. 0 = never.", section = ALERTS, position = 23)
	default int logoutWarning()
	{
		return 60;
	}

	@ConfigItem(keyName = "sixHour", name = "Six-hour log", description = "\"6 hour log in 20\" when the six-hour limit is twenty minutes away.", section = ALERTS, position = 24)
	default boolean sixHour()
	{
		return true;
	}

	@Range(min = 0, max = 100)
	@Units(Units.PERCENT)
	@ConfigItem(keyName = "lowHp", name = "Low hitpoints", description = "The lights beat red at or below this share of the hitpoints level. 0 = never.", section = ALERTS, position = 25)
	default int lowHp()
	{
		return 30;
	}

	@Range(min = 0, max = 100)
	@Units(Units.PERCENT)
	@ConfigItem(keyName = "lowPrayer", name = "Low prayer", description = "The lights beat pale blue at or below this share of the prayer level. 0 = never.", section = ALERTS, position = 26)
	default int lowPrayer()
	{
		return 15;
	}

	@ConfigItem(keyName = "specReady", name = "Special attack ready", description = "One cyan pulse on the last light when the special attack bar has filled up again.", section = ALERTS, position = 27)
	default boolean specReady()
	{
		return true;
	}

	@ConfigItem(keyName = "inventoryFull", name = "Inventory full", description = "\"BAG FULL\" when the inventory fills up while training.", section = ALERTS, position = 28)
	default boolean inventoryFull()
	{
		return true;
	}

	@ConfigItem(keyName = "cannon", name = "Cannon out of ammo", description = "\"CANNON\" when the cannon has fired its last ball.", section = ALERTS, position = 29)
	default boolean cannon()
	{
		return true;
	}

	@ConfigItem(keyName = "grandExchange", name = "Grand Exchange offers", description = "\"GE DONE\" when an offer finishes while the Grand Exchange window is closed.", section = ALERTS, position = 30)
	default boolean grandExchange()
	{
		return true;
	}

	@ConfigItem(keyName = "metronome", name = "Game tick metronome", description = "A decimal point steps along the tubes with every game tick.", section = ALERTS, position = 31)
	default boolean metronome()
	{
		return false;
	}

	@ConfigItem(keyName = "hunterTraps", name = "Hunter traps", description = "One light for each trap: yellow waiting, green caught something, red failed. Needs RuneLite's Hunter plugin switched on.", section = ALERTS, position = 32)
	default boolean hunterTraps()
	{
		return true;
	}

	// ------------------------------------------------------------------ events
	@ConfigSection(name = "Events", description = "What gets a line or a show.", position = 40, closedByDefault = true)
	String EVENTS = "events";

	@ConfigItem(keyName = "welcome", name = "Welcome at login", description = "The game's greeting and the levels left to max at the first login of the day; later logins only the levels left.", section = EVENTS, position = 41)
	default boolean welcome()
	{
		return true;
	}

	@ConfigItem(keyName = "pets", name = "Pets", description = "The game's line for a pet and a long round of fireworks.", section = EVENTS, position = 42)
	default boolean pets()
	{
		return true;
	}

	@ConfigItem(keyName = "quests", name = "Quests", description = "\"Quest done\" with the quest's name, and fireworks.", section = EVENTS, position = 43)
	default boolean quests()
	{
		return true;
	}

	@ConfigItem(keyName = "diaries", name = "Achievement diaries", description = "\"Falador Hard diary done\", how many of the 48 are done, and fireworks.", section = EVENTS, position = 44)
	default boolean diaries()
	{
		return true;
	}

	@ConfigItem(keyName = "collectionLog", name = "Collection log", description = "\"CLOG\" and the new item. Needs the game setting \"Collection log - New addition notification\" (chat message or popup).", section = EVENTS, position = 45)
	default boolean collectionLog()
	{
		return true;
	}

	@Range(min = 0, max = 2_000_000_000)
	@Units(" gp")
	@ConfigItem(keyName = "lootValue", name = "Loot worth at least", description = "A drop worth this much shows its name and its value. Chests, raids and caskets need RuneLite's Loot Tracker switched on. 0 = never.", section = EVENTS, position = 46)
	default int lootValue()
	{
		return 1_000_000;
	}

	@ConfigItem(keyName = "killCounts", name = "Kill counts", description = "\"Vorkath 279\" after a boss kill, a raid or a clue.", section = EVENTS, position = 47)
	default boolean killCounts()
	{
		return true;
	}

	@Range(min = 1, max = 1000)
	@ConfigItem(keyName = "killCountEvery", name = "Kill counts: every", description = "1 = every kill. 10 = the first kill and every tenth.", section = EVENTS, position = 48)
	default int killCountEvery()
	{
		return 1;
	}

	@ConfigItem(keyName = "personalBests", name = "Personal bests", description = "\"PB 1.43\" for a new best time.", section = EVENTS, position = 49)
	default boolean personalBests()
	{
		return true;
	}

	@ConfigItem(keyName = "slayer", name = "Slayer", description = "Kills left on the task (a number the tracker can show), \"SLAYED\" when it is done, \"SUPERIOR\" when one appears.", section = EVENTS, position = 50)
	default boolean slayer()
	{
		return true;
	}

	@ConfigItem(keyName = "rift", name = "Guardians of the Rift", description = "\"START 30\" counting down to the start of a game, and \"PORTAL\" with its direction when one opens.", section = EVENTS, position = 51)
	default boolean rift()
	{
		return true;
	}

	@ConfigItem(keyName = "deaths", name = "Deaths", description = "\"Oh dear you are dead!\"", section = EVENTS, position = 52)
	default boolean deaths()
	{
		return true;
	}

	@ConfigItem(keyName = "places", name = "Places", description = "The names of bosses, raids, minigames and dungeons on arrival.", section = EVENTS, position = 53)
	default boolean places()
	{
		return true;
	}

	@ConfigItem(keyName = "cities", name = "Places: cities too", description = "\"Hello Falador\" on arriving in a city.", section = EVENTS, position = 54)
	default boolean cities()
	{
		return false;
	}

	@ConfigItem(keyName = "forestry", name = "Forestry events", description = "The event's name when one appears nearby: rising roots, a sapling, a leprechaun ...", section = EVENTS, position = 55)
	default boolean forestry()
	{
		return true;
	}

	@ConfigItem(keyName = "birdhouses", name = "Birdhouses", description = "\"BIRD RUN\" once the birdhouses are ready, as RuneLite's Time Tracking plugin remembers them.", section = EVENTS, position = 56)
	default boolean birdhouses()
	{
		return true;
	}

	// ------------------------------------------------------------------ connection
	@ConfigSection(name = "Connection", description = "How the clock is found. The side panel shows whether it is.", position = 90, closedByDefault = true)
	String CONNECTION = "connection";

	@ConfigItem(keyName = "syncTime", name = "Set the clock from this PC", description = "Sets the clock's date and time each time it is found.", section = CONNECTION, position = 91)
	default boolean syncTime()
	{
		return true;
	}

	@ConfigItem(keyName = "statusMessages", name = "Say so in chat", description = "A line in the chat box when the clock is found, lost, or cannot be opened.", section = CONNECTION, position = 92)
	default boolean statusMessages()
	{
		return true;
	}

	@ConfigItem(keyName = "port", name = "Serial port", description = "Empty: find the clock by itself. Otherwise the port it is on, such as COM5 or /dev/ttyACM0. The side panel has a list to pick from.", section = CONNECTION, position = 93)
	default String port()
	{
		return "";
	}
}
