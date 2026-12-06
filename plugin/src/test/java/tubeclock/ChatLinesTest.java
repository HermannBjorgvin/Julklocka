package tubeclock;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertNull;
import org.junit.Test;

/** The game's own wording, as RuneLite's and Dink's tests have it, against what the clock is told. */
public class ChatLinesTest
{
	private static String line(String raw)
	{
		ChatLines.News news = ChatLines.read(ChatLines.plain(raw));
		return news == null ? null : news.line;
	}

	@Test
	public void counts()
	{
		assertEquals("O C 279 Vorkath", line("Your Vorkath kill count is: <col=ff0000>279</col>."));
		assertEquals("O C 279 Vorkath", line("Your Vorkath kill count is: @mes_hl_red@279</col>."));
		assertEquals("O C 1627 Hespori", line("Your Hespori kill count is: 1,627."));
		assertEquals("O C 123 Gauntlet", line("Your Gauntlet completion count is: <col=ff0000>123</col>."));
		assertEquals("O C 277 Barrows", line("Your Barrows chest count is: <col=ff0000>277</col>."));
		assertEquals("O C 227 Yama", line("Your Yama success count is: 227"));
		assertEquals("O C 4 Wintertodt", line("Your subdued Wintertodt count is: <col=ff0000>4</col>."));
		assertEquals("O C 42 Tombs_of_Amascut", line("Your completed Tombs of Amascut count is: <col=ff0000>42</col>."));
		assertEquals("O C 536 Rifts_closed", line("Amount of rifts you have closed: <col=ef1020>536</col>."));
		assertEquals("O C 2823 Medium_clues", line("<col=3300ff>You have completed 2,823 medium Treasure Trails</col>"));
		assertNull(line("Your Canifis Rooftop lap count is: <col=ff0000>2</col>."));
		assertNull(line("Your herbiboar harvest count is: <col=ff0000>4091</col>."));
	}

	@Test
	public void personalBests()
	{
		assertEquals("O M PB 0 3.01", line("Fight duration: <col=ff0000>3:01</col> (new personal best)."));
		assertEquals("O M PB 0 1.36.40", line("Fight duration: <col=ff0000>1:36.40</col> (new personal best)"));
		assertEquals("O M PB 0 6.35", line("Subdued in <col=ef1020>6:35</col> (new personal best)."));
		assertEquals("O M PB 0 10.24", line("Challenge duration: <col=ff0000>10:24</col> (new personal best)."));
		assertEquals("O M PB 0 17.00", line("Theatre of Blood completion time: <col=ff0000>17:00</col> (new personal best)"));
		assertEquals("O M PB 0 8.31", line("Challenge complete: The Wardens. Duration: <col=ef1020>8:30</col><br>Tombs of Amascut challenge completion time: <col=ef1020>8:31</col> (new personal best)"));
		assertEquals("O M PB 0 7.47", line("Floor 5 time: <col=ff0000>3:10</col>. Personal best: 3:04<br>Overall time: <col=ff0000>7:47</col> (new personal best)<br>"));
		assertEquals("O M PB 0 37.04.20", line("<col=ef20ff>Congratulations - your raid is complete!</col><br>Team size: <col=ff0000>24+ players</col> Duration:</col> <col=ff0000>37:04.20</col> (new personal best)</col>>"));
		assertNull(line("Lap duration: @mes_hl_red@1:01</col> (new personal best)."));
		assertNull(line("Floor 2 time: <col=ff0000>0:47</col> (new personal best)"));
		assertNull(line("Theatre of Blood total completion time: 25:28.80 (new personal best)"));
		assertNull(line("Fight duration: <col=ff0000>3:05</col>. Personal best: 3:01."));
	}

	@Test
	public void events()
	{
		assertEquals("O E SUPERIOR", line("@mes_hl_red@A superior foe has appeared...</col>"));
		assertEquals("O E TASK", line("You have completed your task! You killed 125 Kalphite. You gained 11,513 xp."));
		assertEquals("O E PET", line("You have a funny feeling like you're being followed."));
		assertEquals("O E PET2", line("You feel something weird sneaking into your backpack."));
		assertEquals("O E PET3", line("You have a funny feeling like you would have been followed..."));
		assertEquals("O E CANNON", line("<col=ef1020>Your cannon is out of ammo!</col>"));
		assertEquals("O H 10", line("You will be logged out in approximately 10 minutes."));
		assertEquals("O G 30", line("The rift will become active in 30 seconds."));
		assertEquals("O G 0", line("The rift becomes active!"));
		assertEquals("O G 60", line("The Portal Guardians will keep their rifts open for another 30 seconds."));
		assertEquals("O Q Cooks_Assistant", line("Congratulations, you've completed a quest: <col=0b0bb5>Cook's Assistant</col>"));
		assertEquals("O Q The_Fremennik_Trials", line("Congratulations, you've completed a quest: @q_mes@The Fremennik Trials"));
		assertEquals("Chompy_bird_hat", line("New item added to your collection log: <col=ef1020>Chompy bird hat</col>"));
		assertEquals("Blue_dhide_chaps_t", line("New item added to your collection log: Blue d'hide chaps (t)"));
		assertNull(line("[Dankermen] pajdank has a funny feeling like he's being followed: Rocky at 5,850,317 XP."));
		assertNull(line("You have a funny feeling you're being watched."));
	}
}
