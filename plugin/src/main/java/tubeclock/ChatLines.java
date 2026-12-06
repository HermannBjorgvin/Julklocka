package tubeclock;

import java.util.Locale;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

/**
 * What the game's chat lines mean to the clock. Kept apart from the plugin so the patterns can be tested against real
 * messages without a game (ChatLinesTest; its samples are from RuneLite's and Dink's own tests).
 */
final class ChatLines
{
	enum Kind
	{
		PET, QUEST, CANNON, SLAYER, SIX_HOUR, RIFT, COLLECTION, BEST, COUNT
	}

	static final class News
	{
		final Kind kind;
		final String line;  // for the clock; for COLLECTION the item as one word (the plugin gathers a tick's items)

		News(Kind kind, String line)
		{
			this.kind = kind;
			this.line = line;
		}
	}

	/** Markup: tags, and the colour macros (@mes_hl_red@) that reach plugins unexpanded. */
	private static final Pattern MARKUP = Pattern.compile("(<[^>]*>)|(@[^@\\s]+@)");
	/** "Your Vorkath kill count is: 279." Also success (Yama), completion (Gauntlet) and chest (Barrows) counts. */
	private static final Pattern KILLS = Pattern.compile("^Your (.+?) (?:kill|success|completion|chest) count is: ?([\\d,]+)", Pattern.CASE_INSENSITIVE);
	/** "Your completed Tombs of Amascut count is: 42." and "Your subdued Wintertodt count is: 4." */
	private static final Pattern RAIDS = Pattern.compile("^Your (?:completed|subdued) (.+?) count is: ?([\\d,]+)", Pattern.CASE_INSENSITIVE);
	/** "Amount of rifts you have closed: 536." */
	private static final Pattern RIFTS = Pattern.compile("rifts you have closed: ([\\d,]+)", Pattern.CASE_INSENSITIVE);
	/** "You have completed 2,823 medium Treasure Trails" */
	private static final Pattern CLUES = Pattern.compile("You have completed ([\\d,]+) (\\w+) Treasure Trails?", Pattern.CASE_INSENSITIVE);
	/** "You will be logged out in approximately 30 minutes." */
	private static final Pattern SIX_HOUR = Pattern.compile("logged out in approximately (\\d+) minutes", Pattern.CASE_INSENSITIVE);
	/** "The rift will become active in 30 seconds." */
	private static final Pattern RIFT_START = Pattern.compile("rift will become active in (\\d+) seconds", Pattern.CASE_INSENSITIVE);
	/** "New item added to your collection log: Draconic visage" */
	private static final Pattern COLLECTION = Pattern.compile("New item added to your collection log: (.+)", Pattern.CASE_INSENSITIVE);
	/**
	 * "Fight duration: 3:01 (new personal best).", "Subdued in 6:35 ...", "Theatre of Blood completion time: 17:00 ...",
	 * "Overall time: 7:47 ...". Not an agility lap, a single floor, or a raid's total time beside its completion time.
	 */
	private static final Pattern BEST = Pattern.compile(
		"(?:(?<!Lap )(?:Fight |Challenge |Corrupted challenge )?duration:|Subdued in|(?<!total )completion time:"
			+ "|The Fractured Archive: Total completion time:|Overall time:) ?([0-9:]+(?:\\.[0-9]+)?)\\.? \\(new personal best\\)",
		Pattern.CASE_INSENSITIVE);
	/** "Congratulations, you've completed a quest: Cook's Assistant" */
	private static final Pattern QUEST = Pattern.compile("completed a quest: (.+)", Pattern.CASE_INSENSITIVE);

	private ChatLines()
	{
	}

	static String plain(String raw)
	{
		return MARKUP.matcher(raw.replace("<br>", "\n")).replaceAll("").replace(' ', ' ').trim();
	}

	/** A name as one word of letters and digits: "Tombs of Amascut" becomes Tombs_of_Amascut. */
	static String word(String name)
	{
		return name.replace("'", "").replaceAll("[^A-Za-z0-9]+", "_").replaceAll("^_|_$", "");
	}

	private static String cut(String word, int length)
	{
		return word.substring(0, Math.min(word.length(), length));
	}

	/** The news in a game message (already through plain()), or null. */
	static News read(String plain)
	{
		String text = plain.toLowerCase(Locale.ROOT);
		Matcher m;
		if (text.contains("funny feeling like you're being followed"))
		{
			return new News(Kind.PET, "O E PET");
		}
		if (text.contains("something weird sneaking into your backpack"))
		{
			return new News(Kind.PET, "O E PET2");
		}
		if (text.contains("funny feeling like you would have been followed"))
		{
			return new News(Kind.PET, "O E PET3");
		}
		if ((m = QUEST.matcher(plain)).find())
		{
			String name = word(m.group(1));
			return new News(Kind.QUEST, name.isEmpty() ? "O E QUEST" : "O Q " + cut(name, 44));
		}
		if (text.contains("your cannon is out of ammo"))
		{
			return new News(Kind.CANNON, "O E CANNON");
		}
		if (text.contains("a superior foe has appeared"))
		{
			return new News(Kind.SLAYER, "O E SUPERIOR");
		}
		if (text.startsWith("you have completed your task!"))  // the count reaching 0 also happens when a task is cancelled
		{
			return new News(Kind.SLAYER, "O E TASK");
		}
		if ((m = SIX_HOUR.matcher(plain)).find())
		{
			return new News(Kind.SIX_HOUR, "O H " + m.group(1));
		}
		if ((m = RIFT_START.matcher(plain)).find())
		{
			return new News(Kind.RIFT, "O G " + m.group(1));
		}
		if (text.contains("will keep their rifts open for another 30 seconds"))
		{
			return new News(Kind.RIFT, "O G 60");  // the next game follows a minute later
		}
		if (text.contains("the rift becomes active"))
		{
			return new News(Kind.RIFT, "O G 0");
		}
		if ((m = COLLECTION.matcher(plain)).find())
		{
			String item = cut(word(m.group(1)), 40);
			return item.isEmpty() ? null : new News(Kind.COLLECTION, item);
		}
		if (!text.startsWith("preparation") && (m = BEST.matcher(plain)).find())
		{
			return new News(Kind.BEST, "O M PB 0 " + m.group(1).replace(':', '.'));
		}
		if ((m = KILLS.matcher(plain)).find() || (m = RAIDS.matcher(plain)).find())
		{
			return new News(Kind.COUNT, "O C " + m.group(2).replace(",", "") + " " + cut(word(m.group(1)), 40));
		}
		if ((m = RIFTS.matcher(plain)).find())
		{
			return new News(Kind.COUNT, "O C " + m.group(1).replace(",", "") + " Rifts_closed");
		}
		if ((m = CLUES.matcher(plain)).find())
		{
			String tier = m.group(2).toLowerCase(Locale.ROOT);
			return new News(Kind.COUNT, "O C " + m.group(1).replace(",", "") + " " + Character.toUpperCase(tier.charAt(0)) + tier.substring(1) + "_clues");
		}
		return null;
	}
}
