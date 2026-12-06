package tubeclock;

/**
 * Plays the game's side of the protocol to the clock, without the game.
 * <pre>
 *   ./gradlew simulate                            a short training session: login, XP drops, a level-up, idling
 *   ./gradlew simulate --args="99 Woodcutting"    the 99 show
 *   ./gradlew simulate --args="main"              a near-maxed account logs in and gets 99 Mining while training Runecraft
 *   ./gradlew simulate --args="time"              sets the clock's date and time from this computer
 *   ./gradlew simulate --args="O E PET"           any line of the protocol
 * </pre>
 */
public class Simulator
{
	private static final ClockLink link = new ClockLink();

	public static void main(String[] args) throws Exception
	{
		link.onConnect(() -> System.out.println("clock found"));
		if (args.length == 0)
		{
			session();
		}
		else if (args[0].equals("time"))
		{
			link.sendTime();
		}
		else if (args[0].equals("main"))
		{
			mainAccount();
		}
		else if (args[0].equals("99"))
		{
			say("O D " + (args.length > 1 ? args[1] : "Woodcutting") + " 99", 0);
		}
		else
		{
			say(String.join(" ", args), 0);
		}
		link.close();
	}

	private static void say(String line, long thenWaitMs) throws InterruptedException
	{
		System.out.println(line);
		link.send(line);
		Thread.sleep(thenWaitMs);
	}

	/** Hiscores of a real account, 101 levels from max. */
	private static final String[][] MAIN = {
		{"Attack", "99", "13788452"}, {"Defence", "99", "13147124"}, {"Strength", "99", "13617959"},
		{"Hitpoints", "99", "20026725"}, {"Ranged", "99", "13980625"}, {"Prayer", "99", "13039960"},
		{"Magic", "95", "9545035"}, {"Cooking", "99", "13312015"}, {"Woodcutting", "95", "9121238"},
		{"Fletching", "99", "13070047"}, {"Fishing", "88", "4485005"}, {"Firemaking", "99", "13034661"},
		{"Crafting", "84", "3227519"}, {"Smithing", "87", "4175750"}, {"Mining", "98", "12565082"},
		{"Herblore", "99", "13034551"}, {"Agility", "86", "3772031"}, {"Thieving", "99", "13035395"},
		{"Slayer", "80", "2104793"}, {"Farming", "99", "13088256"}, {"Runecraft", "94", "8006719"},
		{"Hunter", "96", "9694258"}, {"Construction", "85", "3407223"}, {"Sailing", "99", "13035945"},
	};

	private static void mainAccount() throws InterruptedException
	{
		say("O E LOGIN", 0);
		say("O N Adventurer", 0);
		for (String[] skill : MAIN)
		{
			say("O I " + String.join(" ", skill), 0);
		}
		Thread.sleep(16000);  // the welcome and "101 levels to max"
		// Guardians of the Rift: Runecraft is what is being trained, Mining comes along and is 14 drops from 99.
		// The tracker follows Runecraft, then switches to Mining for its last ten drops.
		int rc = 8006719, mining = 13034431 - 14 * 120;
		say("O I Mining 98 " + mining, 0);
		for (int i = 0; i < 14; i++)
		{
			rc += 900;
			mining += 120;
			say("O X Runecraft 94 " + rc, 0);
			say("O X Mining " + (mining >= 13034431 ? 99 : 98) + " " + mining, 2400);
		}
		for (int i = 0; i < 18; i++)  // the 99 show runs on the clock; keep the link alive meanwhile
		{
			say("O K", 5000);
		}
		say("O E LOGOUT", 500);
	}

	private static void session() throws InterruptedException
	{
		say("O E LOGIN", 9500);
		say("O I Attack 60 273742", 0);
		say("O I Hitpoints 62 333804", 0);
		say("O I Fishing 99 13500000", 0);
		say("O I Woodcutting 50 111000", 500);
		int xp = 111000;
		for (int i = 0; i < 10; i++)  // willow logs, 67.5 xp each; level 51 is at 111,945
		{
			xp += 68;
			say("O X Woodcutting 50 " + xp, 1800);
		}
		say("O K", 0);
		for (int i = 0; i < 4; i++)
		{
			xp += 68;
			say("O X Woodcutting " + (xp >= 111945 ? 51 : 50) + " " + xp, 1800);
		}
		Thread.sleep(6000);  // the level-up plays
		say("O K", 0);
		say("O A 1", 6000);  // idle: the lights blink
		say("O A 0", 0);
		say("O W 1", 4000);  // low hitpoints: the lights beat red
		say("O W 0", 0);
		say("O E DEATH", 9000);
		say("O E LOGOUT", 500);
	}
}
