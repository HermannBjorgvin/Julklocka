package tubeclock;

import net.runelite.client.RuneLite;
import net.runelite.client.externalplugins.ExternalPluginManager;

/** Starts RuneLite with the plugin loaded: ./gradlew run */
public class TubeClockPluginTest
{
	public static void main(String[] args) throws Exception
	{
		ExternalPluginManager.loadBuiltin(TubeClockPlugin.class);
		RuneLite.main(args);
	}
}
