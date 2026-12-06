package tubeclock;

import com.fazecast.jSerialComm.SerialPort;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.Executors;
import java.util.concurrent.Future;
import java.util.concurrent.ScheduledExecutorService;
import java.util.concurrent.ScheduledFuture;
import java.util.concurrent.TimeUnit;
import java.util.function.BiConsumer;
import java.util.function.Consumer;
import lombok.extern.slf4j.Slf4j;

/**
 * The USB serial port of the clock. Everything happens on one background thread, so nothing here ever holds up the
 * game. While the clock is not plugged in the lines are dropped and the port is looked for again every few seconds.
 * Nothing in this class knows about RuneLite: the Simulator uses it too.
 */
@Slf4j
public class ClockLink
{
	public enum State
	{
		/** Not plugged in (or not found yet). */
		SEARCHING,
		CONNECTED,
		/** Found, but the port will not open: another program has it, or no permission. */
		BUSY,
		/** The port named in the settings does not exist. */
		NO_SUCH_PORT
	}

	/**
	 * USB id of the clock's ESP32-C3 (its built-in "USB JTAG/serial debug unit"). Every board with that chip has the
	 * same id. With several plugged in, the one that answers "?" like the clock is taken; the port can also be named.
	 */
	private static final int USB_VENDOR = 0x303A, USB_PRODUCT = 0x1001;
	private static final long RETRY_MS = 3000;
	private static final String CLOCK_ANSWER = "tubes: brightness";  // in what the clock prints for "?"

	private final ScheduledExecutorService worker = Executors.newSingleThreadScheduledExecutor(r ->
	{
		Thread t = new Thread(r, "tube-clock");
		t.setDaemon(true);
		return t;
	});
	private volatile String portName = "";
	private volatile Runnable onConnect = () -> {};
	private volatile Consumer<String> onLine = line -> {};
	private volatile BiConsumer<State, String> onState = (state, port) -> {};
	private volatile State state = State.SEARCHING;
	private volatile String statePort = "";
	private final StringBuilder incoming = new StringBuilder();
	private ScheduledFuture<?> watch, listen;
	private SerialPort port;
	private long retryAt;

	/** The port to use ("COM5", "/dev/ttyACM0"); empty = find the clock by its USB id. */
	public void setPortName(String name)
	{
		String n = name == null ? "" : name.trim();
		if (!n.equals(portName))
		{
			portName = n;
			worker.execute(this::closePort);
		}
	}

	/** Called (on the link's thread) each time the clock has been found and opened: it knows nothing yet. */
	public void onConnect(Runnable r)
	{
		onConnect = r;
	}

	/** Called (on the link's thread) with each line the clock sends. */
	public void onLine(Consumer<String> c)
	{
		onLine = c;
	}

	/** Called (on the link's thread) when the state or the port it is about changes. */
	public void onState(BiConsumer<State, String> c)
	{
		onState = c;
	}

	public State state()
	{
		return state;
	}

	/** The port the state is about ("COM5"), or empty. */
	public String statePort()
	{
		return statePort;
	}

	/**
	 * Looks for the clock now and every few seconds from here on, whether or not anything is sent: a clock plugged in
	 * later is found, an unplugged one is noticed, and its answers are read.
	 */
	public synchronized void start()
	{
		if (watch == null)
		{
			watch = worker.scheduleWithFixedDelay(this::poll, 0, RETRY_MS, TimeUnit.MILLISECONDS);
			listen = worker.scheduleWithFixedDelay(this::listen, 250, 250, TimeUnit.MILLISECONDS);
		}
	}

	/** One line of the protocol, without the line end. Returns at once. */
	public void send(String line)
	{
		worker.execute(() -> write(line));
	}

	/** Sets the clock's date and time from this computer's, written on the turn of a second. */
	public void sendTime()
	{
		worker.execute(() ->
		{
			if (!open())
			{
				return;
			}
			try
			{
				Thread.sleep(1000 - System.currentTimeMillis() % 1000);
			}
			catch (InterruptedException e)
			{
				Thread.currentThread().interrupt();
				return;
			}
			java.time.LocalDateTime t = java.time.LocalDateTime.now();
			write(String.format("D %04d-%02d-%02d", t.getYear(), t.getMonthValue(), t.getDayOfMonth()));
			write(String.format("T %02d:%02d:%02d", t.getHour(), t.getMinute(), t.getSecond()));
		});
	}

	/** Lets go of the port once what is waiting has been sent, and stops looking. start() or send() looks again. */
	public synchronized void disconnect()
	{
		if (watch != null)
		{
			watch.cancel(false);
			listen.cancel(false);
			watch = listen = null;
		}
		worker.execute(() ->
		{
			closePort();
			setState(State.SEARCHING, "");
		});
	}

	/** Done when everything sent so far has been written. */
	public Future<?> flush()
	{
		return worker.submit(() -> {});
	}

	/** Sends what is still waiting, then closes the port for good. */
	public void close()
	{
		worker.execute(this::closePort);
		worker.shutdown();
		try
		{
			worker.awaitTermination(3, TimeUnit.SECONDS);
		}
		catch (InterruptedException e)
		{
			Thread.currentThread().interrupt();
		}
	}

	/** The serial ports of this computer, as they can be named in setPortName(). */
	public static List<String> portNames()
	{
		List<String> names = new ArrayList<>();
		try
		{
			boolean windows = System.getProperty("os.name", "").toLowerCase().contains("win");
			for (SerialPort p : SerialPort.getCommPorts())
			{
				names.add(windows ? p.getSystemPortName() : p.getSystemPortPath());
			}
		}
		catch (RuntimeException | LinkageError e)
		{
			log.warn("Tube clock: cannot list the serial ports", e);
		}
		return names;
	}

	private void poll()
	{
		try
		{
			if (open())
			{
				write("");  // an empty line means nothing to the clock; a failed write means it was unplugged
			}
		}
		catch (RuntimeException e)
		{
			log.warn("Tube clock: link error", e);
		}
	}

	/** The clock's answers come a moment after the question: they are read a few times a second. */
	private void listen()
	{
		try
		{
			if (port != null && port.isOpen())
			{
				read();
			}
		}
		catch (RuntimeException e)
		{
			log.warn("Tube clock: link error", e);
		}
	}

	private void write(String line)
	{
		if (!open())
		{
			return;
		}
		byte[] out = (line + "\n").getBytes(StandardCharsets.US_ASCII);
		if (port.writeBytes(out, out.length) != out.length)
		{
			log.info("Tube clock: lost the clock on {}", port.getSystemPortName());
			closePort();  // unplugged
			setState(State.SEARCHING, "");
			return;
		}
		read();
	}

	/** What the clock has answered so far, line by line. */
	private void read()
	{
		int waiting = port.bytesAvailable();
		if (waiting <= 0)
		{
			return;
		}
		byte[] in = new byte[Math.min(waiting, 4096)];
		int n = port.readBytes(in, in.length);
		for (int i = 0; i < n; i++)
		{
			char c = (char) (in[i] & 0x7F);
			if (c != '\n' && c != '\r')
			{
				if (incoming.length() < 200)
				{
					incoming.append(c);
				}
				continue;
			}
			if (incoming.length() > 0)
			{
				String line = incoming.toString();
				incoming.setLength(0);
				log.debug("Tube clock says: {}", line);
				onLine.accept(line);
			}
		}
	}

	private boolean open()
	{
		if (port != null && port.isOpen())
		{
			return true;
		}
		long now = System.currentTimeMillis();
		if (now < retryAt)
		{
			return false;
		}
		retryAt = now + RETRY_MS;
		List<SerialPort> candidates = new ArrayList<>();
		String name = portName;
		try
		{
			if (!name.isEmpty())
			{
				candidates.add(SerialPort.getCommPort(name));
			}
			else
			{
				for (SerialPort p : SerialPort.getCommPorts())
				{
					if (p.getVendorID() == USB_VENDOR && p.getProductID() == USB_PRODUCT)
					{
						candidates.add(p);
					}
				}
			}
		}
		catch (RuntimeException e)
		{
			setState(name.isEmpty() ? State.SEARCHING : State.NO_SUCH_PORT, name);
			return false;
		}
		// With one candidate it is the clock. With several boards of the same chip plugged in, the one that answers
		// like the clock; if none does (it may be busy with a show), the first that opens.
		SerialPort fallback = null;
		String busy = null;
		for (SerialPort p : candidates)
		{
			p.setComPortParameters(115200, 8, SerialPort.ONE_STOP_BIT, SerialPort.NO_PARITY);
			p.setComPortTimeouts(SerialPort.TIMEOUT_WRITE_BLOCKING, 0, 1000);
			// DTR and RTS are left as the system sets them when a port is opened (both raised). The chip's USB port
			// resets the chip when RTS is raised while DTR is not; clearing them before opening (jSerialComm's
			// clearDTR / clearRTS) passes through exactly that state and restarts the clock. Tried on Linux.
			if (!p.openPort())
			{
				busy = busy == null ? p.getSystemPortName() : busy;
				continue;
			}
			if (candidates.size() == 1 || answersLikeTheClock(p))
			{
				return accept(p);
			}
			p.closePort();
			fallback = fallback == null ? p : fallback;
		}
		if (fallback != null && fallback.openPort())
		{
			return accept(fallback);
		}
		if (busy != null)
		{
			setState(State.BUSY, busy);
		}
		else
		{
			setState(name.isEmpty() ? State.SEARCHING : State.NO_SUCH_PORT, name);
		}
		return false;
	}

	private boolean accept(SerialPort p)
	{
		port = p;
		incoming.setLength(0);
		setState(State.CONNECTED, p.getSystemPortName());
		onConnect.run();
		return true;
	}

	private static boolean answersLikeTheClock(SerialPort p)
	{
		byte[] ask = "?\n".getBytes(StandardCharsets.US_ASCII);
		if (p.writeBytes(ask, ask.length) != ask.length)
		{
			return false;
		}
		StringBuilder heard = new StringBuilder();
		long until = System.currentTimeMillis() + 1200;
		while (System.currentTimeMillis() < until)
		{
			int waiting = p.bytesAvailable();
			if (waiting > 0)
			{
				byte[] in = new byte[Math.min(waiting, 4096)];
				int n = p.readBytes(in, in.length);
				heard.append(new String(in, 0, Math.max(n, 0), StandardCharsets.US_ASCII));
				if (heard.indexOf(CLOCK_ANSWER) >= 0)
				{
					return true;
				}
			}
			try
			{
				Thread.sleep(40);
			}
			catch (InterruptedException e)
			{
				Thread.currentThread().interrupt();
				return false;
			}
		}
		return false;
	}

	private void setState(State s, String about)
	{
		String p = about == null ? "" : about;
		if (s == state && p.equals(statePort))
		{
			return;
		}
		state = s;
		statePort = p;
		switch (s)
		{
			case CONNECTED:
				log.info("Tube clock: connected on {}", p);
				break;
			case BUSY:
				log.warn("Tube clock: found on {} but the port will not open (in use by another program, or no permission:"
					+ " on Linux the user must be in the dialout group)", p);
				break;
			case NO_SUCH_PORT:
				log.warn("Tube clock: there is no serial port {}", p);
				break;
			default:
				break;
		}
		onState.accept(s, p);
	}

	private void closePort()
	{
		if (port != null)
		{
			port.closePort();
			port = null;
		}
		retryAt = 0;
	}
}
