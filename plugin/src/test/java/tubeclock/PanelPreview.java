package tubeclock;

import java.awt.Dimension;
import java.awt.Graphics2D;
import java.awt.image.BufferedImage;
import java.io.File;
import javax.imageio.ImageIO;
import javax.swing.SwingUtilities;
import net.runelite.client.ui.PluginPanel;

/**
 * Draws the side panel into a picture without starting RuneLite:  ./gradlew panel --args="panel.png"
 * (connected, with the settings a clock would report).
 */
public class PanelPreview
{
	public static void main(String[] args) throws Exception
	{
		try
		{
			Class.forName("net.runelite.client.ui.laf.RuneLiteLAF").getMethod("setup").invoke(null);  // RuneLite's dark look
		}
		catch (ReflectiveOperationException | LinkageError e)
		{
			System.out.println("(RuneLite's look and feel is not available: drawn with Java's own)");
		}
		File out = new File(args.length > 0 ? args[0] : "panel.png");
		boolean connected = args.length < 2 || !args[1].equals("off");
		SwingUtilities.invokeAndWait(() ->
		{
			ClockPanel panel = new ClockPanel(new ClockPanel.Host()
			{
				public void send(String line)
				{
					System.out.println("-> " + line);
				}

				public void setTime()
				{
				}

				public void choosePort(String name)
				{
				}

				public String port()
				{
					return "";
				}

				public void tryIt(String what)
				{
				}

				public void follow(String skill)
				{
				}

				public void view(int number)
				{
				}
			}, TubeClockConfig.TrackerView.XP_TO_NEXT_LEVEL);
			if (connected)
			{
				panel.state(ClockLink.State.CONNECTED, "COM5");
				panel.line("tubes: brightness 7 of 9, supply 70.0 V | lights: brightness 15 of 25, hue 141 | night off 1-6 | strikes 1 | power-on show 2 | page 0");
				panel.line("zone ICELAND | summer time by rule, now off | 24-hour | face 0");
			}
			int width = PluginPanel.PANEL_WIDTH;
			panel.setSize(width, 2000);
			layout(panel);
			Dimension size = new Dimension(width, panel.getPreferredSize().height);
			panel.setSize(size);
			layout(panel);
			BufferedImage image = new BufferedImage(size.width, size.height, BufferedImage.TYPE_INT_RGB);
			Graphics2D g = image.createGraphics();
			panel.paint(g);
			g.dispose();
			try
			{
				ImageIO.write(image, "png", out);
				System.out.println("wrote " + out.getAbsolutePath() + " " + size.width + "x" + size.height);
			}
			catch (java.io.IOException e)
			{
				throw new RuntimeException(e);
			}
		});
		System.exit(0);
	}

	private static void layout(java.awt.Container c)
	{
		c.doLayout();
		for (java.awt.Component child : c.getComponents())
		{
			if (child instanceof java.awt.Container)
			{
				layout((java.awt.Container) child);
			}
		}
	}
}
