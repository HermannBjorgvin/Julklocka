package tubeclock;

import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.List;
import java.util.Map;
import lombok.extern.slf4j.Slf4j;
import net.runelite.api.coords.WorldPoint;
import net.runelite.client.plugins.Plugin;
import net.runelite.client.plugins.PluginManager;
import net.runelite.client.plugins.hunter.HunterPlugin;

/**
 * The player's Hunter traps, as RuneLite's own Hunter plugin tracks them (it has to be switched on). That plugin
 * knows every kind of trap and whose it is; this only reads its list. The trap class is not public, so its state is
 * read by reflection: if RuneLite ever changes it, the lights for traps stop and nothing else does.
 */
@Slf4j
final class HunterTraps
{
	private final PluginManager pluginManager;
	private Plugin hunter;
	private Method getState;
	private boolean broken;

	HunterTraps(PluginManager pluginManager)
	{
		this.pluginManager = pluginManager;
	}

	/**
	 * One letter per trap, from west to east: O open (waiting), F full (something caught), E empty (it failed),
	 * T in between. Empty when there are none.
	 */
	String read()
	{
		if (broken)
		{
			return "";
		}
		try
		{
			if (hunter == null)
			{
				for (Plugin p : pluginManager.getPlugins())
				{
					if (p instanceof HunterPlugin)
					{
						hunter = p;
					}
				}
			}
			if (hunter == null || !pluginManager.isPluginEnabled(hunter))
			{
				return "";
			}
			Map<?, ?> traps = ((HunterPlugin) hunter).getTraps();
			List<Map.Entry<?, ?>> list = new ArrayList<>(traps.entrySet());
			list.sort((a, b) ->
			{
				WorldPoint p = (WorldPoint) a.getKey(), q = (WorldPoint) b.getKey();
				return p.getX() != q.getX() ? Integer.compare(p.getX(), q.getX()) : Integer.compare(p.getY(), q.getY());
			});
			StringBuilder states = new StringBuilder();
			for (Map.Entry<?, ?> e : list)
			{
				Object trap = e.getValue();
				if (getState == null)
				{
					getState = trap.getClass().getDeclaredMethod("getState");
					getState.setAccessible(true);
				}
				char state = String.valueOf(getState.invoke(trap)).charAt(0);
				if ("OFET".indexOf(state) >= 0 && states.length() < 8)
				{
					states.append(state);
				}
			}
			return states.toString();
		}
		catch (ReflectiveOperationException | RuntimeException | LinkageError e)
		{
			broken = true;
			log.warn("Tube clock: cannot read the Hunter plugin's traps; the lights will not show them", e);
			return "";
		}
	}
}
