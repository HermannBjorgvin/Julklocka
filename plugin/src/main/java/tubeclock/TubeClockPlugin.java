package tubeclock;

import com.google.inject.Provides;
import java.awt.Color;
import java.awt.Graphics2D;
import java.awt.image.BufferedImage;
import java.time.LocalDate;
import java.util.Arrays;
import java.util.Collection;
import java.util.EnumMap;
import java.util.HashMap;
import java.util.HashSet;
import java.util.LinkedHashSet;
import java.util.Locale;
import java.util.Map;
import java.util.Set;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import javax.inject.Inject;
import javax.swing.SwingUtilities;
import lombok.extern.slf4j.Slf4j;
import net.runelite.api.ChatMessageType;
import net.runelite.api.Client;
import net.runelite.api.Constants;
import net.runelite.api.GameState;
import net.runelite.api.GrandExchangeOfferState;
import net.runelite.api.Item;
import net.runelite.api.MenuAction;
import net.runelite.api.Player;
import net.runelite.api.ScriptID;
import net.runelite.api.Skill;
import net.runelite.api.coords.WorldPoint;
import net.runelite.api.events.ActorDeath;
import net.runelite.api.events.ChatMessage;
import net.runelite.api.events.CommandExecuted;
import net.runelite.api.events.GameObjectDespawned;
import net.runelite.api.events.GameObjectSpawned;
import net.runelite.api.events.GameStateChanged;
import net.runelite.api.events.GameTick;
import net.runelite.api.events.GrandExchangeOfferChanged;
import net.runelite.api.events.GraphicChanged;
import net.runelite.api.events.HitsplatApplied;
import net.runelite.api.events.ItemContainerChanged;
import net.runelite.api.events.MenuEntryAdded;
import net.runelite.api.events.NpcSpawned;
import net.runelite.api.events.ScriptPreFired;
import net.runelite.api.events.StatChanged;
import net.runelite.api.events.VarbitChanged;
import net.runelite.api.gameval.InterfaceID;
import net.runelite.api.gameval.NpcID;
import net.runelite.api.gameval.ObjectID;
import net.runelite.api.gameval.SpotanimID;
import net.runelite.api.gameval.VarClientID;
import net.runelite.api.gameval.VarPlayerID;
import net.runelite.api.gameval.VarbitID;
import net.runelite.api.widgets.Widget;
import net.runelite.api.widgets.WidgetUtil;
import net.runelite.client.chat.ChatMessageManager;
import net.runelite.client.chat.QueuedMessage;
import net.runelite.client.config.ConfigManager;
import net.runelite.client.config.RuneScapeProfileType;
import net.runelite.client.eventbus.Subscribe;
import net.runelite.client.events.ClientShutdown;
import net.runelite.client.events.ConfigChanged;
import net.runelite.client.events.NpcLootReceived;
import net.runelite.client.events.ServerNpcLoot;
import net.runelite.client.game.ItemManager;
import net.runelite.client.game.ItemStack;
import net.runelite.client.plugins.Plugin;
import net.runelite.client.plugins.PluginDescriptor;
import net.runelite.client.plugins.PluginManager;
import net.runelite.client.plugins.loottracker.LootReceived;
import net.runelite.client.ui.ClientToolbar;
import net.runelite.client.ui.NavigationButton;
import net.runelite.http.api.loottracker.LootRecordType;

/**
 * Tells the VFD tube clock on USB what happens in the game. The clock decides what to show; this plugin only reports,
 * and never sends anything to the game. Every line starts with "O " (the protocol is described at the top of
 * firmware/src/osrs.h):
 * <pre>
 *   O K                       still here, every few seconds. The clock answers "O ?" when it knows no skills
 *   O I skill level xp        a skill as it stands (after login, and whenever the clock has to be told again)
 *   O X skill level xp        a skill after an XP drop
 *   O A 0|1                   busy / idle
 *   O B 0|1                   somebody at mouse or keyboard / nobody for a while
 *   O W 0|1|2                 fine / hitpoints low / prayer low
 *   O T                       a game tick (metronome)
 *   O L seconds warn          time left before the idle logout (-1 in combat), and whether to warn
 *   O E LOGIN|LOGIN2|LOGOUT|KICKED|DEATH|PET|PET2|PET3|QUEST|FULL|GE|CANNON|SUPERIOR|SPEC
 *   O J kills                 kills left on the slayer task
 *   O G seconds               Guardians of the Rift starts in so many seconds
 *   O H minutes               the six-hour limit is so many minutes away
 *   O M kind n text           CLOG (collection log item), LOOT (n = value), PB (personal best time)
 *   O Q name                  a quest completed
 *   O N name                  the character's name, spaces as underscores
 *   O C count what            a boss kill count or raid completion count the game just announced ("Vorkath")
 *   O P kind name             arrived somewhere (C city, B boss, R raid, M minigame, D dungeon)
 *   O Y done name             an achievement diary completed: diaries done now, and which
 *   O D skill level           play that level-up (from the ::clock command)
 *   O S key value             a setting of the game part (scroll, track, idletext, fireworks, view), at every sync
 *   O F skill|AUTO            the skill the tracker follows (the side panel, or "Show on clock" on the skills tab)
 *   O U states                the player's Hunter traps, one letter each (O open, F full, E empty, T between); - = none
 *   O E PORTAL[.SE]           Guardians of the Rift: a portal opened (and where);  O E BIRDS  the birdhouses are ready
 *   O P F name                a Forestry event appeared
 * </pre>
 * The clock's own settings (the "The clock" section of the panel) use the clock's ordinary serial commands, sent when
 * one is changed in the panel: T, D, Z, A, M, B, G, H, C, W, N (see CLOCK.md).
 */
@Slf4j
@PluginDescriptor(
	name = "Tube Clock",
	description = "XP, level-ups and idling on the VFD tube clock over USB",
	tags = {"xp", "level", "idle", "clock", "usb"}
)
public class TubeClockPlugin extends Plugin
{
	private static final int KEEP_ALIVE_TICKS = 8;  // 4.8 s; the clock gives up after 20 s of silence
	private static final int INVENTORY = 93;        // id of the backpack's item container
	private static final int DIARY_READ_TICKS = 5;  // varbits are not all in on the first ticks after login
	private static final int SETTLE_TICKS = 2;      // after login or a hop the stats arrive: not XP drops
	private static final long AWAY_MS = 30_000;     // no mouse or keyboard for this long: nobody is watching
	private static final long SIX_HOURS_MS = 6 * 3600 * 1000L;
	private static final long SIX_HOUR_WARNING_MS = 340 * 60_000L;  // as RuneLite's Idle Notifier: 20 minutes before
	private static final long COMBAT_LOGOUT_MS = 20 * 60_000L;       // being hit holds the idle logout off this long
	private static final int RIFT_PORTAL = 43729;                    // the portal to the huge guardian remains (object id)
	private static final int RIFT_INTERFACE = 746, RIFT_PORTAL_TEXT = 28;  // "SE 0:24" while a portal is open
	private static final Pattern COMPASS = Pattern.compile("^([NS]?[EW]?)\\b");
	/** Where RuneLite's Time Tracking keeps each birdhouse: "state:seconds", ready 50 minutes after it was seeded. */
	private static final int[] BIRDHOUSES = {VarPlayerID.BIRDHOUSE_TRANSMIT_A, VarPlayerID.BIRDHOUSE_TRANSMIT_B,
		VarPlayerID.BIRDHOUSE_TRANSMIT_C, VarPlayerID.BIRDHOUSE_TRANSMIT_D};
	private static final long BIRDHOUSE_SECONDS = 50 * 60;

	/** A message box: "Congratulations! You have completed all of the hard tasks in the Falador area" */
	private static final Pattern DIARY_BOX = Pattern.compile("completed all of the (.+?) tasks in the (.+?) area", Pattern.CASE_INSENSITIVE);

	@Inject
	private Client client;

	@Inject
	private TubeClockConfig config;

	@Inject
	private ItemManager itemManager;

	@Inject
	private ConfigManager configManager;

	@Inject
	private ClientToolbar clientToolbar;

	@Inject
	private ChatMessageManager chatMessageManager;

	@Inject
	private PluginManager pluginManager;

	private ClockPanel panel;
	private NavigationButton navButton;

	private final ClockLink link = new ClockLink();
	private final Map<Skill, Integer> lastXp = new EnumMap<>(Skill.class);
	private volatile boolean resync;  // the clock knows nothing (just plugged in, restarted, or the plugin just started)
	private boolean loggedIn;
	private GameState lastState = GameState.UNKNOWN;
	private long accountHash = -1;
	private RuneScapeProfileType profileType;  // standard, Leagues, Deadman, beta ...: each has its own stats
	private long sessionStart;
	private long connectedAt;          // the six-hour limit counts from here: a login, a hop or a reconnect
	private boolean reconnecting, sixHourSent;
	private boolean welcomePending;
	private int tick, ticksLoggedIn, settleTicks;
	// idle
	private long lastActive, lastXpAt, lastHitAt;
	private final long[] gaps = new long[8];  // between the last XP drops of this stretch of training
	private int nGaps;
	private WorldPoint lastSpot;
	private boolean armed, idleSent, awaySent;
	private int warnSent, slayerSent = -1, lastSpec = -1;
	// logout timer
	private int combatTicks;           // counts down after a hit on me: the idle logout does not run in combat
	private int lastIdleTicks;
	private boolean logoutWarnSent, logoutHeldSent;
	// places
	private int lastRegion = -1;
	private String lastPlace;
	private boolean placeSeen;         // the place the character logs in at is not announced
	// inventory, diaries, Grand Exchange
	private boolean inventoryFull, fullPending;
	private long fullSentAt;
	private final Map<Integer, Integer> diaries = new HashMap<>();  // varbit -> value; empty until read after login
	private final Set<Integer> diariesTold = new HashSet<>();       // announced from the message box, before the varbit moved
	// collection log: one tick's new items go out as one piece of news; the chat line and the popup are the same item
	private final Set<String> newItems = new LinkedHashSet<>();
	private final Map<String, Integer> itemsTold = new HashMap<>();
	private boolean popupStarted;
	// training helpers
	private HunterTraps hunterTraps;
	private String trapsSent = "";
	private boolean portalHere, portalTold, birdsTold;
	private int portalSeenTick;
	private final Map<String, Long> forestryTold = new HashMap<>();
	private String lootTold = "";
	private int lootToldTick;
	private final GrandExchangeOfferState[] offers = new GrandExchangeOfferState[8];

	@Provides
	TubeClockConfig provideConfig(ConfigManager configManager)
	{
		return configManager.getConfig(TubeClockConfig.class);
	}

	@Override
	protected void startUp()
	{
		panel = new ClockPanel(new ClockPanel.Host()
		{
			@Override
			public void send(String line)
			{
				link.send(line);
			}

			@Override
			public void setTime()
			{
				link.sendTime();
			}

			@Override
			public void choosePort(String name)
			{
				configManager.setConfiguration(TubeClockConfig.GROUP, "port", name);
			}

			@Override
			public String port()
			{
				return config.port();
			}

			@Override
			public void tryIt(String what)
			{
				TubeClockPlugin.this.tryIt(new String[] {what});
			}

			@Override
			public void follow(String skill)
			{
				link.send("O F " + skill);
			}

			@Override
			public void view(int number)
			{
				link.send("O S view " + number);
			}
		}, config.trackerView());
		navButton = NavigationButton.builder().tooltip("Tube Clock").icon(icon()).priority(8).panel(panel).build();
		clientToolbar.addNavigation(navButton);

		hunterTraps = new HunterTraps(pluginManager);
		link.setPortName(config.port());
		link.onState((state, port) ->
		{
			SwingUtilities.invokeLater(() -> panel.state(state, port));
			if (!config.statusMessages())
			{
				return;
			}
			switch (state)
			{
				case CONNECTED:
					say("Tube Clock: connected on " + port + ".");
					break;
				case BUSY:
					say("Tube Clock: the clock is on " + port + " but the port will not open. Is another program (a second RuneLite) using it?");
					break;
				case NO_SUCH_PORT:
					say("Tube Clock: there is no serial port " + port + ". Pick another in the Tube Clock side panel.");
					break;
				default:
					say("Tube Clock: the clock is not connected.");
			}
		});
		link.onConnect(() ->
		{
			resync = true;
			if (config.syncTime())
			{
				link.sendTime();
			}
			sendGameSettings();
			link.send("?");  // how the clock is set, for the side panel
		});
		link.onLine(line ->
		{
			if (line.equals("O ?"))  // the clock has forgotten the skills (it restarted, or heard nothing for a while)
			{
				resync = true;
			}
			else
			{
				SwingUtilities.invokeLater(() -> panel.line(line));
			}
		});
		loggedIn = client.getGameState() == GameState.LOGGED_IN;
		forgetSession();
		sessionStart = connectedAt = System.currentTimeMillis();
		sixHourSent = false;
		resync = true;
		link.start();  // looks for the clock from now on, also at the login screen
	}

	@Override
	protected void shutDown()
	{
		link.send("O E LOGOUT");
		link.disconnect();
		lastXp.clear();
		clientToolbar.removeNavigation(navButton);
	}

	/** A line in the chat box from the plugin (it shows once somebody is logged in). */
	private void say(String text)
	{
		chatMessageManager.queue(QueuedMessage.builder().type(ChatMessageType.CONSOLE).runeLiteFormattedMessage(text).build());
	}

	/** The side panel's icon: an 8 in seven segments. */
	private static BufferedImage icon()
	{
		BufferedImage image = new BufferedImage(16, 16, BufferedImage.TYPE_INT_ARGB);
		Graphics2D g = image.createGraphics();
		g.setColor(new Color(0x6A, 0xF2, 0xD4));
		int[][] segments = {{5, 1, 6, 2}, {5, 7, 6, 2}, {5, 13, 6, 2}, {3, 2, 2, 5}, {11, 2, 2, 5}, {3, 9, 2, 5}, {11, 9, 2, 5}};
		for (int[] r : segments)
		{
			g.fillRect(r[0], r[1], r[2], r[3]);
		}
		g.dispose();
		return image;
	}

	/** RuneLite is closing: the clock goes back to being a clock at once instead of after its 20 s time-out. */
	@Subscribe
	public void onClientShutdown(ClientShutdown e)
	{
		link.send("O E LOGOUT");
		e.waitFor(link.flush());
	}

	/** The few values the clock itself needs for the game part. It keeps them in RAM, so they go out at every sync. */
	private void sendGameSettings()
	{
		link.send("O S scroll " + config.scrollMs());
		link.send("O S track " + config.trackSeconds());
		link.send("O S idletext " + (config.idleTexts() ? 1 : 0));
		link.send("O S fireworks " + config.fireworksFrom());
		link.send("O S view " + config.trackerView().ordinal());
	}

	/**
	 * A setting changed. Only the few the clock itself keeps are sent, and only the one that changed: sending them
	 * all would undo the number picked with DOWN every time some other box is ticked.
	 */
	@Subscribe
	public void onConfigChanged(ConfigChanged e)
	{
		if (!TubeClockConfig.GROUP.equals(e.getGroup()))
		{
			return;
		}
		switch (e.getKey())
		{
			case "port":
				link.setPortName(config.port());
				break;
			case "syncTime":
				if (config.syncTime())
				{
					link.sendTime();
				}
				break;
			case "scrollMs":
				link.send("O S scroll " + config.scrollMs());
				break;
			case "trackSeconds":
				link.send("O S track " + config.trackSeconds());
				break;
			case "idleTexts":
				link.send("O S idletext " + (config.idleTexts() ? 1 : 0));
				break;
			case "fireworksFrom":
				link.send("O S fireworks " + config.fireworksFrom());
				break;
			case "trackerView":
				link.send("O S view " + config.trackerView().ordinal());
				SwingUtilities.invokeLater(() -> panel.showView(config.trackerView()));
				break;
			case "collectionLog":
				warnAboutCollectionLog();
				break;
			default:
				break;  // what the plugin reports: nothing for the clock
		}
	}

	private void warnAboutCollectionLog()
	{
		if (config.collectionLog() && loggedIn && client.getVarbitValue(VarbitID.OPTION_COLLECTION_NEW_ITEM) == 0)
		{
			say("Tube Clock: new collection log items cannot be shown while the game setting \"Collection log - New addition notification\" is off.");
		}
	}

	@Subscribe
	public void onGameStateChanged(GameStateChanged e)
	{
		GameState state = e.getGameState();
		switch (state)
		{
			case LOGGING_IN:
			case HOPPING:
				// Only here, not at LOGGED_IN: that state also follows every region load, and a level-up in the
				// ticks after one must stay a level-up.
				settleTicks = SETTLE_TICKS;
				diaries.clear();  // read again once the new world's varbits are in
				ticksLoggedIn = 0;
				reconnecting = true;
				break;
			case CONNECTION_LOST:
				reconnecting = true;
				break;
			case LOADING:
				portalHere = false;  // the scene is built again: what is still there spawns again
				break;
			case LOGGED_IN:
				if (reconnecting)  // the game's six-hour limit starts again with every login, hop and reconnect
				{
					reconnecting = false;
					connectedAt = System.currentTimeMillis();
					sixHourSent = false;
				}
				// A hop to a world with other stats (a League, Deadman, a beta world) or another account: a new session,
				// or every skill would look as if it had just jumped. Total-level, PvP and free worlds share the
				// ordinary stats, so the kind of profile is compared, not the world's flags.
				long hash = client.getAccountHash();
				RuneScapeProfileType type = RuneScapeProfileType.getCurrent(client);
				if (loggedIn && (hash != accountHash || type != profileType))
				{
					endSession("O E LOGOUT");
				}
				accountHash = hash;
				profileType = type;
				if (!loggedIn)
				{
					loggedIn = true;
					forgetSession();
					sessionStart = System.currentTimeMillis();
					resync = true;
					welcomePending = config.welcome();
				}
				break;
			case LOGIN_SCREEN:
				if (loggedIn)
				{
					// Not asked for: thrown out for idling, at the six-hour limit, or after the connection dropped
					int idle = Math.min(client.getKeyboardIdleTicks(), client.getMouseIdleTicks());
					boolean kicked = idle >= client.getIdleTimeout() - 100
						|| System.currentTimeMillis() - connectedAt >= SIX_HOURS_MS - 120_000
						|| lastState == GameState.CONNECTION_LOST;
					endSession(kicked ? "O E KICKED" : "O E LOGOUT");
				}
				break;
			default:
				break;
		}
		lastState = state;
	}

	private void endSession(String line)
	{
		loggedIn = false;
		lastXp.clear();
		forgetSession();
		link.send(line);
	}

	private void forgetSession()
	{
		ticksLoggedIn = 0;
		lastRegion = -1;
		lastPlace = null;
		placeSeen = false;
		inventoryFull = fullPending = false;
		armed = idleSent = awaySent = logoutWarnSent = logoutHeldSent = false;
		nGaps = 0;
		lastSpot = null;
		warnSent = 0;
		slayerSent = lastSpec = -1;
		lastXpAt = lastActive = 0;
		diaries.clear();
		diariesTold.clear();
		newItems.clear();
		itemsTold.clear();
		forestryTold.clear();
		trapsSent = "";
		portalHere = portalTold = birdsTold = false;
		Arrays.fill(offers, null);
	}

	@Subscribe
	public void onStatChanged(StatChanged e)
	{
		Integer before = lastXp.put(e.getSkill(), e.getXp());
		if (before == null || settleTicks > 0)
		{
			link.send(skillLine('I', e.getSkill(), e.getLevel(), e.getXp()));  // as it stands, not a drop
			return;
		}
		if (before == e.getXp())
		{
			return;  // a boost or drain: nothing the clock shows
		}
		link.send(skillLine('X', e.getSkill(), e.getLevel(), e.getXp()));
		long now = System.currentTimeMillis(), gap = now - lastXpAt;
		if (gap >= 120_000)
		{
			nGaps = 0;  // a new stretch of training
		}
		else if (gap > 400)  // several skills in one tick count once
		{
			gaps[nGaps++ % gaps.length] = gap;
		}
		lastXpAt = lastActive = now;
		armed = true;
	}

	@Subscribe
	public void onGameTick(GameTick e)
	{
		if (settleTicks > 0)
		{
			settleTicks--;
		}
		Player me = client.getLocalPlayer();
		if (resync && settleTicks == 0)  // not on the first ticks after a login: the stats may not all be in
		{
			resync = false;
			sendGameSettings();
			if (me != null && me.getName() != null)
			{
				link.send("O N " + word(me.getName()));
			}
			for (Skill skill : Skill.values())
			{
				int xp = client.getSkillExperience(skill);
				lastXp.put(skill, xp);
				link.send(skillLine('I', skill, client.getRealSkillLevel(skill), xp));
			}
			idleSent = awaySent = false;  // the clock starts from "busy, fine, somebody here"
			warnSent = 0;
			slayerSent = -1;
			trapsSent = "";
		}
		if (welcomePending && settleTicks == 0)
		{
			// The full welcome once a day for each character, remembered across restarts of RuneLite
			welcomePending = false;
			String today = LocalDate.now().toString();
			boolean again = today.equals(configManager.getRSProfileConfiguration(TubeClockConfig.GROUP, "welcomedOn"));
			link.send(again ? "O E LOGIN2" : "O E LOGIN");
			configManager.setRSProfileConfiguration(TubeClockConfig.GROUP, "welcomedOn", today);
		}
		if (++tick % KEEP_ALIVE_TICKS == 0)
		{
			link.send("O K");
		}
		if (config.metronome())
		{
			link.send("O T");
		}
		long sinceConnect = System.currentTimeMillis() - connectedAt;
		if (!sixHourSent && sinceConnect >= SIX_HOUR_WARNING_MS)
		{
			sixHourSent = true;
			send(config.sixHour(), "O H " + Math.max(1, (SIX_HOURS_MS - sinceConnect) / 60_000));
		}
		reportAway();
		reportIdle(me);
		reportHitpoints();
		reportSlayerAndSpec();
		reportLogoutTimer();
		reportTraps();
		reportPortal();
		reportBirdhouses();
		reportPlace(me);
		if (fullPending)  // the inventory filled up on the last tick: news only if it filled by training, not at the bank
		{
			fullPending = false;
			long now = System.currentTimeMillis();
			if (config.inventoryFull() && now - lastXpAt < 3000 && now - fullSentAt > 60_000 && !bankOpen())
			{
				fullSentAt = now;
				link.send("O E FULL");
			}
		}
		if (!newItems.isEmpty())
		{
			String first = newItems.iterator().next();
			send(config.collectionLog(), "O M CLOG 0 " + (newItems.size() == 1 ? first : newItems.size() + "_new_items"));
			newItems.clear();
		}
		if (++ticksLoggedIn == DIARY_READ_TICKS)
		{
			warnAboutCollectionLog();
			for (int[] area : Diaries.VARBITS)
			{
				for (int varbit : area)
				{
					diaries.put(varbit, client.getVarbitValue(varbit));
				}
			}
		}
	}

	private int inputIdleTicks()
	{
		return Math.min(client.getKeyboardIdleTicks(), client.getMouseIdleTicks());
	}

	/** Nobody at the keys for half a minute: the clock keeps its shows until somebody is back. */
	private void reportAway()
	{
		boolean away = inputIdleTicks() * (long) Constants.CLIENT_TICK_LENGTH > AWAY_MS;
		if (away != awaySent)
		{
			awaySent = away;
			link.send(away ? "O B 1" : "O B 0");
		}
	}

	/**
	 * Idle = what the character was doing has stopped. XP drops and hits arm it; moving to another tile disarms it,
	 * because then somebody is playing. Armed, it fires once nothing has happened (no animation, no target, no click,
	 * no key) for the configured delay and no XP has come for one and a half times the longest of the last gaps
	 * between drops, so slow methods (a round of traps) do not blink between catches. In a fight it waits 15 s after
	 * the last hit.
	 */
	private void reportIdle(Player me)
	{
		if (me == null)
		{
			return;
		}
		long now = System.currentTimeMillis();
		WorldPoint spot = me.getWorldLocation();
		boolean moved = lastSpot != null && !spot.equals(lastSpot);
		lastSpot = spot;
		boolean acting = me.getAnimation() != -1 || me.getInteracting() != null;
		// somebody clicking or typing is playing, whatever the character does (as RuneLite's Idle Notifier)
		boolean input = now - client.getMouseLastPressedMillis() < 1000 || client.getKeyboardIdleTicks() < 10;
		if (moved)
		{
			armed = false;
			lastActive = now;
		}
		else if (acting || input)
		{
			lastActive = now;  // keeps it quiet, but does not arm it: a teleport, a meal or an emote is not training
		}
		if (input && idleSent)
		{
			armed = false;  // the alert has been answered: quiet until the next XP drop, however long what follows takes
		}
		long delay = config.idleDelay() * 1000L;
		long longest = 0;
		for (int i = 0; i < Math.min(nGaps, gaps.length); i++)
		{
			longest = Math.max(longest, gaps[i]);
		}
		long sinceXp = Math.max(delay, Math.min(longest * 3 / 2, 120_000));
		boolean fight = now - lastHitAt < 60_000;
		if (fight)
		{
			sinceXp = Math.max(sinceXp, 15_000);
		}
		// one lone XP drop (a quest reward, a bone) is not a rhythm that can stop
		// with traps out, the lights show the traps: waiting for them is not idling
		boolean idle = delay > 0 && armed && trapsSent.isEmpty() && (nGaps > 0 || fight) && now - lastActive >= delay
			&& now - lastXpAt >= sinceXp && now - lastHitAt >= Math.min(sinceXp, 15_000);
		if (idle != idleSent)
		{
			idleSent = idle;
			link.send(idle ? "O A 1" : "O A 0");
		}
	}

	private void reportHitpoints()
	{
		// Nightmare Zone absorption stands in for hitpoints: at 1 HP with absorptions nothing is wrong
		int hp = client.getBoostedSkillLevel(Skill.HITPOINTS) + client.getVarbitValue(VarbitID.NZONE_ABSORB_POTION_EFFECTS);
		int maxHp = client.getRealSkillLevel(Skill.HITPOINTS);
		int prayer = client.getBoostedSkillLevel(Skill.PRAYER), maxPrayer = client.getRealSkillLevel(Skill.PRAYER);
		int warn = config.lowHp() > 0 && hp > 0 && hp * 100 <= config.lowHp() * maxHp ? 1
			: config.lowPrayer() > 0 && prayer * 100 <= config.lowPrayer() * maxPrayer ? 2 : 0;
		if (warn != warnSent)
		{
			warnSent = warn;
			link.send("O W " + warn);
		}
	}

	/** Kills left on the slayer task, and the special attack bar filling up (it counts to 1000). */
	private void reportSlayerAndSpec()
	{
		int left = config.slayer() ? client.getVarpValue(VarPlayerID.SLAYER_COUNT) : 0;
		if (left != slayerSent && ticksLoggedIn >= DIARY_READ_TICKS)  // not on the first ticks: the varps may not be in
		{
			slayerSent = left;
			link.send("O J " + left);
		}
		int spec = client.getVarpValue(VarPlayerID.SA_ENERGY);
		// regenerated (10 % a time), not refilled at a pool or by a potion
		if (spec >= 1000 && lastSpec >= 0 && lastSpec < 1000 && spec - lastSpec <= 100 && config.specReady())
		{
			link.send("O E SPEC");
		}
		lastSpec = spec;
	}

	/**
	 * The game logs out a player who has not touched mouse or keyboard for client.getIdleTimeout() client ticks
	 * (5 minutes unless changed in the game's settings). While the character is being hit that is held off, but only
	 * until 20 minutes have passed without a click or a key. "Held": already idle past the ordinary limit, so the
	 * logout comes the moment the hits stop (crabs that have stopped being aggressive).
	 */
	private void reportLogoutTimer()
	{
		if (combatTicks > 0)
		{
			combatTicks--;
		}
		int idle = inputIdleTicks();
		long left;
		boolean held = false;
		if (combatTicks > 0)
		{
			long inputAgo = Math.min(System.currentTimeMillis() - client.getMouseLastPressedMillis(),
				client.getKeyboardIdleTicks() * (long) Constants.CLIENT_TICK_LENGTH);
			left = Math.max(0, (COMBAT_LOGOUT_MS - inputAgo) / 1000);
			held = idle >= client.getIdleTimeout();
		}
		else
		{
			left = Math.max(0, (client.getIdleTimeout() - idle) * (long) Constants.CLIENT_TICK_LENGTH / 1000);
		}
		boolean warn = config.logoutWarning() > 0 && left <= config.logoutWarning();
		boolean touched = idle < lastIdleTicks;  // mouse or keyboard was used: the timer started again
		lastIdleTicks = idle;
		if (warn || warn != logoutWarnSent || held != logoutHeldSent || touched || tick % KEEP_ALIVE_TICKS == 0)
		{
			logoutWarnSent = warn;
			logoutHeldSent = held;
			link.send("O L " + left + " " + (warn ? 1 : held ? 2 : 0));
		}
	}

	/** Hunter traps: one light each. Sent when they change, and every few seconds while there are any. */
	private void reportTraps()
	{
		String traps = config.hunterTraps() ? hunterTraps.read() : "";
		if (!traps.equals(trapsSent) || (!traps.isEmpty() && tick % KEEP_ALIVE_TICKS == 0))
		{
			trapsSent = traps;
			link.send("O U " + (traps.isEmpty() ? "-" : traps));
		}
	}

	/**
	 * Guardians of the Rift: a portal to the huge guardian remains has opened. The game shows where ("SE 0:24") in
	 * the minigame's interface; the portal itself is an object. Either tells, the interface also where.
	 */
	private void reportPortal()
	{
		Widget text = client.getWidget(RIFT_INTERFACE, RIFT_PORTAL_TEXT);
		String where = "";
		if (text != null && !text.isHidden() && text.getText() != null)
		{
			Matcher m = COMPASS.matcher(ChatLines.plain(text.getText()).toUpperCase(Locale.ROOT));
			where = m.find() ? m.group(1) : "";
		}
		boolean open = !where.isEmpty() || (portalHere && tick - portalSeenTick >= 1);
		if (open && !portalTold)
		{
			send(config.rift(), "O E PORTAL" + (where.isEmpty() ? "" : "." + where));
		}
		portalTold = open;
	}

	/** The birdhouses, as RuneLite's Time Tracking plugin remembers them: news once when all that are seeded are ready. */
	private void reportBirdhouses()
	{
		if (!config.birdhouses() || tick % 50 != 0)
		{
			return;
		}
		int seeded = 0, ready = 0;
		long now = System.currentTimeMillis() / 1000;
		for (int varp : BIRDHOUSES)
		{
			String stored = configManager.getRSProfileConfiguration("timetracking", "birdhouse." + varp);
			if (stored == null)
			{
				continue;
			}
			try
			{
				String[] parts = stored.split(":");
				int state = Integer.parseInt(parts[0]);
				if (state > 0 && state % 3 == 0)  // seeded
				{
					seeded++;
					ready += now >= Long.parseLong(parts[1]) + BIRDHOUSE_SECONDS ? 1 : 0;
				}
			}
			catch (RuntimeException e)
			{
				// not in the form expected: no news
			}
		}
		boolean all = seeded > 0 && ready == seeded;
		if (all && !birdsTold)
		{
			link.send("O E BIRDS");
		}
		birdsTold = all;
	}

	@Subscribe
	public void onGameObjectSpawned(GameObjectSpawned e)
	{
		switch (e.getGameObject().getId())
		{
			case RIFT_PORTAL:
				portalHere = true;
				portalSeenTick = tick;
				break;
			case ObjectID.GATHERING_EVENT_RISING_ROOTS:
			case ObjectID.GATHERING_EVENT_RISING_ROOTS_SPECIAL:
				forestry("Rising_roots");
				break;
			case ObjectID.GATHERING_EVENT_SAPLING_1X1:
			case ObjectID.GATHERING_EVENT_SAPLING_2X2:
			case ObjectID.GATHERING_EVENT_SAPLING_3X3:
				forestry("Sapling");
				break;
			default:
				break;
		}
	}

	@Subscribe
	public void onGameObjectDespawned(GameObjectDespawned e)
	{
		if (e.getGameObject().getId() == RIFT_PORTAL)
		{
			portalHere = false;
		}
	}

	/** Forestry events that arrive as characters (as RuneLite's Woodcutting plugin recognises them). */
	@Subscribe
	public void onNpcSpawned(NpcSpawned e)
	{
		int id = e.getNpc().getId();
		if (id >= NpcID.GATHERING_EVENT_FLOWERING_TREE_BUSH_COL01 && id <= NpcID.GATHERING_EVENT_FLOWERING_TREE_BUSH_COL07)
		{
			forestry("Bushes");  // the flowering tree's bushes
		}
		else if (id == NpcID.GATHERING_EVENT_WOODCUTTING_LEPRECHAUN)
		{
			forestry("Leprechaun");
		}
		else if (id == NpcID.GATHERING_EVENT_POACHERS_FOX_OUTDOORS || id == NpcID.GATHERING_EVENT_POACHERS_FOX_INDOORS)
		{
			forestry("Poachers");
		}
		else if (id == NpcID.GATHERING_EVENT_PHEASANT_FORESTER)
		{
			forestry("Pheasants");
		}
		else if (id == NpcID.GATHERING_EVENT_BEES_BEEBOX_4)
		{
			forestry("Bees");
		}
		else if (id == NpcID.GATHERING_EVENT_ENCHANTED_RITUAL_DRYAD)
		{
			forestry("Ritual");
		}
		else if (id == NpcID.GATHERING_EVENT_ENTLINGS_NPC_01)
		{
			forestry("Entlings");
		}
	}

	/** One event is many roots, bushes or foxes: said once. */
	private void forestry(String name)
	{
		long now = System.currentTimeMillis();
		Long told = forestryTold.get(name);
		if (config.forestry() && (told == null || now - told > 120_000))
		{
			forestryTold.put(name, now);
			link.send("O P F " + name);
		}
	}

	/** The bank is open: a full inventory there was put together on purpose. */
	private boolean bankOpen()
	{
		Widget bank = client.getWidget(InterfaceID.Bankmain.UNIVERSE);
		return bank != null && !bank.isHidden();
	}

	/** A splashed spell is an attack without a hitsplat; it holds the idle logout off like a hit does. */
	@Subscribe
	public void onGraphicChanged(GraphicChanged e)
	{
		if (e.getActor() == client.getLocalPlayer() && e.getActor().getGraphic() == SpotanimID.FAILEDSPELL_IMPACT)
		{
			combatTicks = 8;
		}
	}

	/** Arriving in a named place (a different one than the last). */
	private void reportPlace(Player me)
	{
		if (me == null)
		{
			return;
		}
		int region = WorldPoint.fromLocalInstance(client, me.getLocalLocation()).getRegionID();
		if (region == lastRegion)
		{
			return;
		}
		lastRegion = region;
		Places.Place place = Places.at(region);
		if (place != null && !place.name.equals(lastPlace))
		{
			lastPlace = place.name;
			if (placeSeen && config.places() && (place.kind != 'C' || config.cities()))
			{
				link.send("O P " + place.kind + " " + word(place.name));
			}
		}
		placeSeen = true;
	}

	@Subscribe
	public void onHitsplatApplied(HitsplatApplied e)
	{
		if (!e.getHitsplat().isMine())
		{
			return;
		}
		lastHitAt = System.currentTimeMillis();  // dealt or taken: a fight is on
		if (e.getActor() == client.getLocalPlayer())
		{
			combatTicks = 8;  // taken: longer than the slowest monster attack. Hits dealt do not stop the idle logout
		}
	}

	@Subscribe
	public void onItemContainerChanged(ItemContainerChanged e)
	{
		if (e.getContainerId() != INVENTORY)
		{
			return;
		}
		int used = 0;
		for (Item item : e.getItemContainer().getItems())
		{
			used += item.getId() > 0 && item.getQuantity() > 0 ? 1 : 0;
		}
		boolean full = used >= 28;
		fullPending = full && !inventoryFull;
		inventoryFull = full;
	}

	@Subscribe
	public void onVarbitChanged(VarbitChanged e)
	{
		Integer before = diaries.get(e.getVarbitId());
		if (before == null)
		{
			return;
		}
		diaries.put(e.getVarbitId(), e.getValue());
		if (Diaries.complete(e.getVarbitId(), before) || !Diaries.complete(e.getVarbitId(), e.getValue())
			|| diariesTold.remove(e.getVarbitId()))
		{
			return;
		}
		tellDiary(e.getVarbitId(), 0);
	}

	private void tellDiary(int told, int extra)
	{
		int done = extra;
		String name = "";
		for (int a = 0; a < Diaries.VARBITS.length; a++)
		{
			for (int t = 0; t < 4; t++)
			{
				int varbit = Diaries.VARBITS[a][t];
				done += Diaries.complete(varbit, diaries.get(varbit)) ? 1 : 0;
				if (varbit == told)
				{
					name = Diaries.AREAS[a] + "_" + Diaries.TIERS[t];
				}
			}
		}
		send(config.diaries(), "O Y " + done + " " + name);
	}

	/** The game's message box says it too, sometimes before the varbit moves and sometimes when it never does. */
	private void diaryBox(String plain)
	{
		Matcher m = DIARY_BOX.matcher(plain);
		if (!m.find() || diaries.isEmpty())
		{
			return;
		}
		String tier = m.group(1).trim(), area = m.group(2).toLowerCase(Locale.ROOT);
		for (int a = 0; a < Diaries.VARBITS.length; a++)
		{
			for (int t = 0; t < 4; t++)
			{
				int varbit = Diaries.VARBITS[a][t];
				if (area.contains(Diaries.AREAS[a].toLowerCase(Locale.ROOT)) && tier.equalsIgnoreCase(Diaries.TIERS[t])
					&& !Diaries.complete(varbit, diaries.get(varbit)) && diariesTold.add(varbit))
				{
					tellDiary(varbit, 1);
					return;
				}
			}
		}
	}

	/**
	 * A new collection log item as the popup at the top of the screen, for players who have the chat line switched
	 * off (the game setting offers either or both). As RuneLite's Screenshot plugin reads it.
	 */
	@Subscribe
	public void onScriptPreFired(ScriptPreFired e)
	{
		if (e.getScriptId() == ScriptID.NOTIFICATION_START)
		{
			popupStarted = true;
		}
		else if (e.getScriptId() == ScriptID.NOTIFICATION_DELAY && popupStarted)
		{
			popupStarted = false;
			String title = client.getVarcStrValue(VarClientID.NOTIFICATION_TITLE);
			String body = ChatLines.plain(String.valueOf(client.getVarcStrValue(VarClientID.NOTIFICATION_MAIN)));
			if ("Collection log".equalsIgnoreCase(title) && body.toLowerCase(Locale.ROOT).startsWith("new item:"))
			{
				newItem(ChatLines.word(body.substring("new item:".length())));
			}
		}
	}

	private void newItem(String item)
	{
		Integer told = itemsTold.put(item, tick);
		if (!item.isEmpty() && (told == null || tick - told > 10))
		{
			newItems.add(item.substring(0, Math.min(item.length(), 40)));
		}
	}

	/** An offer that was seen buying or selling and is now complete (not the ones already complete at login). */
	@Subscribe
	public void onGrandExchangeOfferChanged(GrandExchangeOfferChanged e)
	{
		int slot = e.getSlot();
		if (slot < 0 || slot >= offers.length)
		{
			return;
		}
		GrandExchangeOfferState now = e.getOffer().getState(), before = offers[slot];
		offers[slot] = now;
		Widget exchange = client.getWidget(InterfaceID.GeOffers.UNIVERSE);
		boolean looking = exchange != null && !exchange.isHidden();  // standing at the Grand Exchange: no news
		if (config.grandExchange() && !looking
			&& ((before == GrandExchangeOfferState.BUYING && now == GrandExchangeOfferState.BOUGHT)
			|| (before == GrandExchangeOfferState.SELLING && now == GrandExchangeOfferState.SOLD)))
		{
			link.send("O E GE");
		}
	}

	/**
	 * A drop worth showing: the most valuable item, if it reaches the configured value. Kills come as ServerNpcLoot
	 * (what the game says was dropped) or, for monsters without it, NpcLootReceived (what appeared on the ground);
	 * chests, raids, caskets and other rewards come from RuneLite's Loot Tracker, which has to be switched on.
	 */
	@Subscribe
	public void onServerNpcLoot(ServerNpcLoot e)
	{
		loot(e.getItems());
	}

	@Subscribe
	public void onNpcLootReceived(NpcLootReceived e)
	{
		loot(e.getItems());
	}

	@Subscribe
	public void onLootReceived(LootReceived e)
	{
		if (e.getType() == LootRecordType.EVENT)
		{
			loot(e.getItems());
		}
	}

	private void loot(Collection<ItemStack> items)
	{
		if (config.lootValue() <= 0 || items == null)
		{
			return;
		}
		long best = 0;
		String name = "";
		for (ItemStack item : items)
		{
			long value = (long) itemManager.getItemPrice(item.getId()) * item.getQuantity();
			if (value > best)
			{
				best = value;
				name = itemManager.getItemComposition(item.getId()).getName();
			}
		}
		String told = name + " " + best;
		if (best >= config.lootValue() && !(told.equals(lootTold) && tick - lootToldTick <= 3))  // one kill, two reports
		{
			lootTold = told;
			lootToldTick = tick;
			String what = word(name);
			link.send("O M LOOT " + Math.min(best, 2_000_000_000L) + " " + what.substring(0, Math.min(what.length(), 40)));
		}
	}

	@Subscribe
	public void onActorDeath(ActorDeath e)
	{
		if (e.getActor() == client.getLocalPlayer() && config.deaths())
		{
			link.send("O E DEATH");
		}
	}

	@Subscribe
	public void onChatMessage(ChatMessage e)
	{
		String plain = ChatLines.plain(e.getMessage());
		switch (e.getType())
		{
			case GAMEMESSAGE:
			case SPAM:
				if ("runelite".equals(e.getName()))
				{
					return;  // written by a plugin, not by the game
				}
				break;
			case FRIENDSCHATNOTIFICATION:  // Chambers of Xeric announces the raid's time here
				if (!plain.startsWith("Congratulations - your raid is complete!"))
				{
					return;
				}
				break;
			case MESBOX:
				diaryBox(plain);
				return;
			default:
				return;  // other players' chat and clan broadcasts
		}
		ChatLines.News news = ChatLines.read(plain);
		if (news == null)
		{
			return;
		}
		switch (news.kind)
		{
			case PET:
				send(config.pets(), news.line);
				break;
			case QUEST:
				send(config.quests(), news.line);
				break;
			case CANNON:
				send(config.cannon(), news.line);
				break;
			case SLAYER:
				send(config.slayer(), news.line);
				break;
			case SIX_HOUR:
				send(config.sixHour(), news.line);
				break;
			case RIFT:
				send(config.rift(), news.line);
				break;
			case COLLECTION:
				newItem(news.line);
				break;
			case BEST:
				send(config.personalBests(), news.line);
				break;
			case COUNT:
				int every = config.killCountEvery();
				long n = Long.parseLong(news.line.split(" ")[2]);
				send(config.killCounts() && (every <= 1 || n == 1 || n % every == 0), news.line);
				break;
			default:
				break;
		}
	}

	private void send(boolean wanted, String line)
	{
		if (wanted)
		{
			link.send(line);
		}
	}

	private static final String USAGE = "::clock level Woodcutting 42 | 99 Fishing | kc 279 | place Falador | task 143 | diary | loot | clog | pb"
		+ " | rift | portal | traps | notraps | forestry | birds | pet | pet2 | pet3 | quest | death | login | login2 | full | ge | cannon | kicked"
		+ " | superior | spec | idle | busy";
	private static final Set<String> EVENTS = new HashSet<>(Arrays.asList(
		"pet", "pet2", "pet3", "quest", "death", "login", "login2", "logout", "full", "ge", "cannon", "kicked", "superior", "spec", "task", "birds"));

	/** "::clock" in the chat box says whether the clock is connected and what can be tried; "::clock pet" plays it. */
	@Subscribe
	public void onCommandExecuted(CommandExecuted e)
	{
		if (!"clock".equalsIgnoreCase(e.getCommand()))
		{
			return;
		}
		if (e.getArguments().length == 0)
		{
			ClockLink.State state = link.state();
			say("Tube Clock: " + (state == ClockLink.State.CONNECTED ? "connected on " + link.statePort()
				: state == ClockLink.State.BUSY ? "found on " + link.statePort() + ", but the port will not open"
				: state == ClockLink.State.NO_SUCH_PORT ? "no serial port " + link.statePort() : "not connected") + ".");
			say("Try: " + USAGE);
		}
		else if (!tryIt(e.getArguments()))
		{
			say("Tube Clock does not know \"" + e.getArguments()[0] + "\". Try: " + USAGE);
		}
	}

	/** Plays a show or an alert on the clock, for the ::clock command and the side panel's buttons. */
	private boolean tryIt(String[] a)
	{
		String what = a[0].toLowerCase(Locale.ROOT);
		switch (what)
		{
			case "level":
				link.send("O D " + (a.length > 1 ? a[1] : "Woodcutting") + " " + (a.length > 2 ? a[2] : "60"));
				break;
			case "99":
				link.send("O D " + (a.length > 1 ? a[1] : "Woodcutting") + " 99");
				break;
			case "place":
				link.send("O P " + (a.length > 1 ? "C " + word(String.join(" ", Arrays.copyOfRange(a, 1, a.length))) : "B Vorkath"));
				break;
			case "diary":
				link.send("O Y 37 Falador_Hard");
				break;
			case "loot":
				link.send("O M LOOT 2150000 Draconic_visage");
				break;
			case "clog":
				link.send("O M CLOG 0 Draconic_visage");
				break;
			case "pb":
				link.send("O M PB 0 1.43");
				break;
			case "rift":
				link.send("O G 30");
				break;
			case "task":
				link.send(a.length > 1 ? "O J " + a[1] : "O E TASK");
				break;
			case "kc":
				link.send("O C " + (a.length > 1 ? a[1] : "279") + " Vorkath");
				break;
			case "portal":
				link.send("O E PORTAL.SE");
				break;
			case "traps":
				link.send("O U OFOET");
				break;
			case "notraps":
				link.send("O U -");
				break;
			case "forestry":
				link.send("O P F Rising_roots");
				break;
			case "idle":
				link.send("O A 1");
				break;
			case "busy":
				link.send("O A 0");
				break;
			default:
				if (!EVENTS.contains(what))
				{
					return false;
				}
				link.send("O E " + what.toUpperCase(Locale.ROOT));
		}
		return true;
	}

	/** "Show on clock" on a skill in the skills tab: the tracker follows that skill (as XP Tracker adds its entry). */
	@Subscribe
	public void onMenuEntryAdded(MenuEntryAdded e)
	{
		if (WidgetUtil.componentToInterface(e.getActionParam1()) != InterfaceID.STATS || !e.getOption().startsWith("View"))
		{
			return;
		}
		String[] words = e.getOption().split(" ");  // "View <col=ff981f>Attack</col> guide"
		if (words.length < 2)
		{
			return;
		}
		String name = ChatLines.plain(words[1]);
		for (Skill skill : Skill.values())
		{
			if (skill.getName().replace(" ", "").equalsIgnoreCase(name))
			{
				client.createMenuEntry(-1).setTarget(words[1]).setOption("Show on clock").setType(MenuAction.RUNELITE)
					.onClick(click ->
					{
						link.send("O F " + name);
						SwingUtilities.invokeLater(() -> panel.showSkill(name));
					});
				return;
			}
		}
	}

	private static String word(String name)
	{
		return ChatLines.word(name);
	}

	private static String skillLine(char kind, Skill skill, int level, int xp)
	{
		return "O " + kind + " " + skill.getName().replace(" ", "") + " " + level + " " + xp;
	}
}
