package tubeclock;

import java.awt.Color;
import java.awt.Font;
import java.awt.GridLayout;
import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import javax.swing.DefaultComboBoxModel;
import javax.swing.JButton;
import javax.swing.JCheckBox;
import javax.swing.JComboBox;
import javax.swing.JComponent;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JSlider;
import javax.swing.JSpinner;
import javax.swing.SpinnerNumberModel;
import javax.swing.border.EmptyBorder;
import javax.swing.event.PopupMenuEvent;
import javax.swing.event.PopupMenuListener;
import net.runelite.api.Skill;
import net.runelite.client.ui.ColorScheme;
import net.runelite.client.ui.FontManager;
import net.runelite.client.ui.PluginPanel;

/**
 * The plugin's side panel: whether the clock is connected, the clock's own settings, what the tracker follows, and
 * buttons that play the shows.
 *
 * The clock's settings are read from the clock (its answer to "?") and every control sends the clock's ordinary
 * serial command at once, so the clock holds the only copy: what its three buttons change shows up here the next time
 * the panel is opened, and nothing here can overwrite the clock behind the player's back.
 */
class ClockPanel extends PluginPanel
{
	/** What the panel needs from the plugin. */
	interface Host
	{
		void send(String line);

		void setTime();

		void choosePort(String name);

		String port();

		void tryIt(String what);

		void follow(String skill);

		void view(int number);
	}

	private static final String FIND = "Find it by itself";
	private static final String AUTO = "Auto (the skill gaining most)";
	/** "tubes: brightness 9 of 9, supply 70.0 V | lights: brightness 15 of 25, hue 141 | night off 1-6 | strikes 2 | power-on show 2 | page 0" */
	private static final Pattern STATUS = Pattern.compile(
		"tubes: brightness (\\d+) of 9.*lights: brightness (\\d+) of 25, hue (\\d+) \\| night off (\\d+)-(\\d+) \\| strikes (\\d+) \\| power-on show (\\d+)");
	/** "zone ICELAND | summer time by rule, now off | 24-hour | face 0" */
	private static final Pattern ZONE = Pattern.compile("zone (\\w+) \\| summer time (by rule|off|on), now \\w+ \\| (\\d+)-hour");
	private static final String[] ZONES = {"Iceland", "Europe", "Britain", "USA"};
	private static final String[] SUMMER = {"By the zone's rule", "Always off", "Always on"};
	private static final String[] STRIKES = {"Never", "Every hour", "Every minute"};
	private static final String[] SHOWS = {"None", "Ceremony", "Grand show"};
	private static final String[][] TRIES = {
		{"Level-up", "level"}, {"Level 99", "99"}, {"Pet", "pet"}, {"Quest", "quest"},
		{"Diary", "diary"}, {"Loot", "loot"}, {"Clog item", "clog"}, {"New PB", "pb"},
		{"Kill count", "kc"}, {"Place", "place"}, {"Slayer done", "task"}, {"Rift start", "rift"},
		{"Rift portal", "portal"}, {"Hunter traps", "traps"}, {"Forestry", "forestry"}, {"Bird run", "birds"},
		{"Welcome", "login"}, {"Bag full", "full"}, {"Death", "death"}, {"Logged out", "kicked"},
	};

	private final Host host;
	private final JLabel status = new JLabel();
	private final JComboBox<String> port = new JComboBox<>();
	private final JButton time = new JButton("Set the time from this PC");
	private final JComboBox<String> zone = new JComboBox<>(ZONES);
	private final JComboBox<String> summer = new JComboBox<>(SUMMER);
	private final JCheckBox hours12 = new JCheckBox("12-hour display");
	private final JSlider tubes = new JSlider(1, 9, 9);
	private final JSlider lights = new JSlider(0, 25, 15);
	private final JSlider hue = new JSlider(0, 359, 141);
	private final JLabel hueLabel = new JLabel("Light colour");
	private final JLabel tubesLabel = new JLabel("Tube brightness"), lightsLabel = new JLabel("Light brightness");
	private final JComboBox<String> strike = new JComboBox<>(STRIKES);
	private final JComboBox<String> show = new JComboBox<>(SHOWS);
	private final JCheckBox night = new JCheckBox("Tubes rest at night");
	private final JSpinner nightFrom = new JSpinner(new SpinnerNumberModel(1, 0, 23, 1));
	private final JSpinner nightTo = new JSpinner(new SpinnerNumberModel(6, 0, 23, 1));
	private final JComboBox<String> skill = new JComboBox<>();
	private final JComboBox<TubeClockConfig.TrackerView> view = new JComboBox<>(TubeClockConfig.TrackerView.values());
	private final List<JComponent> clockControls = new ArrayList<>();
	private final List<JComponent> linkControls = new ArrayList<>();
	private boolean loading;      // values are being put into the controls: not a change by the player
	private boolean connected, known;
	private long sliderSentAt;

	ClockPanel(Host host, TubeClockConfig.TrackerView startView)
	{
		this.host = host;
		setBorder(new EmptyBorder(10, 10, 10, 10));
		setBackground(ColorScheme.DARK_GRAY_COLOR);

		add(title("Tube Clock"));
		status.setFont(FontManager.getRunescapeSmallFont());
		add(status);
		add(labelled("Serial port", port));
		refreshPorts();
		port.addPopupMenuListener(new PopupMenuListener()
		{
			@Override
			public void popupMenuWillBecomeVisible(PopupMenuEvent e)
			{
				refreshPorts();
			}

			@Override
			public void popupMenuWillBecomeInvisible(PopupMenuEvent e)
			{
			}

			@Override
			public void popupMenuCanceled(PopupMenuEvent e)
			{
			}
		});
		port.addActionListener(e ->
		{
			Object chosen = port.getSelectedItem();
			if (!loading && chosen != null)
			{
				host.choosePort(FIND.equals(chosen) ? "" : chosen.toString());
			}
		});

		// ---- what the tracker follows
		add(title("XP tracker"));
		skill.addItem(AUTO);
		for (Skill s : Skill.values())
		{
			skill.addItem(s.getName());
		}
		skill.setToolTipText("The same as UP on the clock. The skills tab has it too: right-click a skill, \"Show on clock\".");
		skill.addActionListener(e ->
		{
			if (!loading)
			{
				host.follow(skill.getSelectedIndex() <= 0 ? "AUTO" : skill.getSelectedItem().toString().replace(" ", ""));
			}
		});
		add(labelled("Skill", skill));
		view.setSelectedItem(startView);
		view.setToolTipText("The same as DOWN on the clock. What it starts with is in the plugin's settings.");
		view.addActionListener(e ->
		{
			if (!loading)
			{
				host.view(view.getSelectedIndex());
			}
		});
		add(labelled("Number shown", view));
		linkControls.add(skill);
		linkControls.add(view);

		// ---- the clock's own settings
		add(title("The clock"));
		time.addActionListener(e -> host.setTime());
		add(time);
		linkControls.add(time);
		add(labelled("Zone", zone));
		zone.setToolTipText("Decides the summer-time rule, the order of the date and the Christmas the countdown aims at.");
		zone.addActionListener(e -> command("Z " + zone.getSelectedIndex()));
		add(labelled("Summer time", summer));
		summer.addActionListener(e -> command("A " + summer.getSelectedIndex()));
		hours12.setToolTipText("No leading zero; the last decimal point is PM.");
		hours12.addActionListener(e -> command(hours12.isSelected() ? "M 12" : "M 24"));
		add(hours12);
		add(labelled(tubesLabel, tubes));
		tubes.addChangeListener(e ->
		{
			tubesLabel.setText("Tube brightness  " + tubes.getValue());
			slide(tubes, "B ");
		});
		add(labelled(lightsLabel, lights));
		lights.addChangeListener(e ->
		{
			lightsLabel.setText("Light brightness  " + lights.getValue());
			slide(lights, "G ");
		});
		tubesLabel.setText("Tube brightness  " + tubes.getValue());
		lightsLabel.setText("Light brightness  " + lights.getValue());
		add(labelled(hueLabel, hue));
		hueLabel.setForeground(Color.getHSBColor(hue.getValue() / 360f, 1f, 1f));  // the label wears the colour
		hue.addChangeListener(e ->
		{
			hueLabel.setForeground(Color.getHSBColor(hue.getValue() / 360f, 1f, 1f));
			slide(hue, "H ");
		});
		add(labelled("Strike", strike));
		strike.setToolTipText("The time spins in and the lights pulse once per hour struck.");
		strike.addActionListener(e -> command("C " + strike.getSelectedIndex()));
		add(labelled("Power-on show", show));
		show.addActionListener(e -> command("W " + show.getSelectedIndex()));
		night.setToolTipText("The tubes switch off between these hours. While the game is on they stay lit.");
		night.addActionListener(e -> nightChanged());
		add(night);
		JPanel hours = new JPanel(new GridLayout(1, 2, 6, 0));
		hours.setOpaque(false);
		hours.add(labelled("From (hour)", nightFrom));
		hours.add(labelled("Until (hour)", nightTo));
		add(hours);
		nightFrom.addChangeListener(e -> nightChanged());
		nightTo.addChangeListener(e -> nightChanged());
		for (JComponent c : new JComponent[] {zone, summer, hours12, tubes, lights, hue, strike, show, night, nightFrom, nightTo})
		{
			clockControls.add(c);
		}

		// ---- the shows
		add(title("Try it"));
		JPanel tries = new JPanel(new GridLayout(0, 2, 4, 4));
		tries.setOpaque(false);
		for (String[] t : TRIES)
		{
			JButton b = new JButton(t[0]);
			b.setFocusPainted(false);
			b.addActionListener(e -> host.tryIt(t[1]));
			tries.add(b);
			linkControls.add(b);
		}
		add(tries);
		JLabel hint = new JLabel("<html><body style='width:150px'>In the chat box, <b>::clock</b> lists the same and says whether the clock is connected.</body></html>");
		hint.setFont(FontManager.getRunescapeSmallFont());
		hint.setForeground(ColorScheme.LIGHT_GRAY_COLOR);
		add(hint);

		state(ClockLink.State.SEARCHING, "");
	}

	/** The panel was opened: ask the clock how it is set, in case its buttons changed something. */
	@Override
	public void onActivate()
	{
		if (connected)
		{
			host.send("?");
		}
	}

	/** On the event thread. */
	void state(ClockLink.State state, String about)
	{
		connected = state == ClockLink.State.CONNECTED;
		if (!connected)
		{
			known = false;
		}
		String text;
		Color colour = ColorScheme.PROGRESS_ERROR_COLOR;
		switch (state)
		{
			case CONNECTED:
				text = "Connected on " + about + ".";
				colour = ColorScheme.PROGRESS_COMPLETE_COLOR;
				break;
			case BUSY:
				text = "The clock is on " + about + ", but the port will not open: another program has it (a second RuneLite?)."
					+ " On Linux the user has to be in the dialout group.";
				break;
			case NO_SUCH_PORT:
				text = "There is no serial port " + about + ". Pick another below.";
				break;
			default:
				text = "Clock not found. Plug it into this computer with a USB-C data cable.";
				colour = ColorScheme.LIGHT_GRAY_COLOR;
		}
		status.setText("<html><body style='width:150px'>" + text + "</body></html>");  // a width, so that it wraps
		status.setForeground(colour);
		enableControls();
	}

	/** A line the clock sent (on the event thread): its settings, if it is its answer to "?". */
	void line(String line)
	{
		Matcher m = STATUS.matcher(line);
		if (m.find())
		{
			loading = true;
			try
			{
				tubes.setValue(Integer.parseInt(m.group(1)));
				lights.setValue(Integer.parseInt(m.group(2)));
				hue.setValue(Integer.parseInt(m.group(3)));
				int from = Integer.parseInt(m.group(4)), to = Integer.parseInt(m.group(5));
				night.setSelected(from != to);
				if (from != to)
				{
					nightFrom.setValue(from);
					nightTo.setValue(to);
				}
				strike.setSelectedIndex(Math.min(Integer.parseInt(m.group(6)), STRIKES.length - 1));
				show.setSelectedIndex(Math.min(Integer.parseInt(m.group(7)), SHOWS.length - 1));
			}
			finally
			{
				loading = false;
			}
			known = true;
			enableControls();
			return;
		}
		m = ZONE.matcher(line);
		if (m.find())
		{
			loading = true;
			try
			{
				for (int i = 0; i < ZONES.length; i++)
				{
					if (ZONES[i].equalsIgnoreCase(m.group(1)))
					{
						zone.setSelectedIndex(i);
					}
				}
				summer.setSelectedIndex("by rule".equals(m.group(2)) ? 0 : "off".equals(m.group(2)) ? 1 : 2);
				hours12.setSelected("12".equals(m.group(3)));
			}
			finally
			{
				loading = false;
			}
		}
	}

	/** The tracker's number was changed in the plugin's settings. */
	void showView(TubeClockConfig.TrackerView v)
	{
		loading = true;
		view.setSelectedItem(v);
		loading = false;
	}

	/** The skill was chosen somewhere else (the skills tab). */
	void showSkill(String name)
	{
		loading = true;
		skill.setSelectedIndex(0);
		for (int i = 1; i < skill.getItemCount(); i++)
		{
			if (skill.getItemAt(i).replace(" ", "").equalsIgnoreCase(name))
			{
				skill.setSelectedIndex(i);
			}
		}
		loading = false;
	}

	private void enableControls()
	{
		for (JComponent c : linkControls)
		{
			c.setEnabled(connected);
		}
		for (JComponent c : clockControls)
		{
			c.setEnabled(connected && known);  // not before the clock has said how it is set
		}
		boolean resting = connected && known && night.isSelected();
		nightFrom.setEnabled(resting);
		nightTo.setEnabled(resting);
	}

	private void refreshPorts()
	{
		loading = true;
		try
		{
			String chosen = host.port();
			DefaultComboBoxModel<String> model = new DefaultComboBoxModel<>();
			model.addElement(FIND);
			for (String name : ClockLink.portNames())
			{
				model.addElement(name);
			}
			if (!chosen.isEmpty() && model.getIndexOf(chosen) < 0)
			{
				model.addElement(chosen);
			}
			port.setModel(model);
			port.setSelectedItem(chosen.isEmpty() ? FIND : chosen);
		}
		finally
		{
			loading = false;
		}
	}

	private void command(String line)
	{
		if (!loading)
		{
			host.send(line);
		}
	}

	/** A slider being dragged: the clock follows, a few times a second, and gets the value it is let go at. */
	private void slide(JSlider slider, String command)
	{
		long now = System.currentTimeMillis();
		if (loading || (slider.getValueIsAdjusting() && now - sliderSentAt < 200))
		{
			return;
		}
		sliderSentAt = now;
		host.send(command + slider.getValue());
	}

	private void nightChanged()
	{
		if (loading)
		{
			return;
		}
		int from = (Integer) nightFrom.getValue(), to = (Integer) nightTo.getValue();
		if (night.isSelected() && from == to)  // the same hour twice means never to the clock
		{
			to = (from + 1) % 24;
			loading = true;
			nightTo.setValue(to);
			loading = false;
		}
		host.send(night.isSelected() ? "N " + from + " " + to : "N 0 0");
		enableControls();
	}

	private static JLabel title(String text)
	{
		JLabel l = new JLabel(text);
		l.setFont(FontManager.getRunescapeBoldFont().deriveFont(Font.BOLD));
		l.setForeground(Color.WHITE);
		l.setBorder(new EmptyBorder(8, 0, 2, 0));
		return l;
	}

	private static JPanel labelled(String text, JComponent control)
	{
		return labelled(new JLabel(text), control);
	}

	private static JPanel labelled(JLabel label, JComponent control)
	{
		JPanel p = new JPanel(new GridLayout(2, 1, 0, 1));
		p.setOpaque(false);
		label.setFont(FontManager.getRunescapeSmallFont());
		label.setForeground(ColorScheme.LIGHT_GRAY_COLOR);
		p.add(label);
		p.add(control);
		return p;
	}
}
