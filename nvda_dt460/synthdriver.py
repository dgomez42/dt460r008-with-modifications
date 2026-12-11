# DECtalk synthesizer driver for NVDA, for a 32-bit dectalk.dll built with the DECtalk 4.60 engine.
# NVDA 2026.1 and later are 64-bit and cannot load a 32-bit DLL, so the DLL runs in dthost.exe (32-bit, next to
# the DLL), which this driver starts and talks to through pipes. The same works with 32-bit NVDA.
from __future__ import annotations

from collections import OrderedDict
import os
import struct
import subprocess
import threading

import config
from logHandler import log
import nvwave
from speech.commands import IndexCommand, CharacterModeCommand, PitchCommand, SpeechCommand
import synthDriverHandler
from synthDriverHandler import synthIndexReached, synthDoneSpeaking
from autoSettingsUtils.driverSetting import BooleanDriverSetting

DRIVER_NAME = "@NAME@"
DRIVER_DESCRIPTION = "@DESCRIPTION@"
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), DRIVER_NAME)
DLL = os.path.join(HERE, "dectalk.dll")
HOST = os.path.join(HERE, "dthost.exe")
END_MARK = 32000
FEED_BYTES = 4096


def _outputDevice():
	try:
		return config.conf["audio"]["outputDevice"]
	except KeyError:
		return config.conf["speech"]["outputDevice"]


class SynthDriver(synthDriverHandler.SynthDriver):
	name = DRIVER_NAME
	description = DRIVER_DESCRIPTION
	supportedSettings = (
		synthDriverHandler.SynthDriver.VoiceSetting(),
		synthDriverHandler.SynthDriver.RateSetting(),
		synthDriverHandler.SynthDriver.PitchSetting(),
		synthDriverHandler.SynthDriver.InflectionSetting(),
		synthDriverHandler.SynthDriver.VolumeSetting(),
		BooleanDriverSetting("pauses", "&Shorten pauses", defaultVal=True),
	)
	supportedCommands = {IndexCommand, CharacterModeCommand, PitchCommand}
	supportedNotifications = {synthIndexReached, synthDoneSpeaking}

	# The user-guide voices (average pitch AP and pitch range PR as the DLL defines them).
	# Pitch and inflection at 50 leave each voice exactly as defined; other values scale from there.
	_voices = OrderedDict([
		("p", ("Paul", 122, 100)), ("b", ("Betty", 208, 140)), ("h", ("Harry", 89, 80)),
		("f", ("Frank", 155, 90)), ("d", ("Dennis", 110, 135)), ("k", ("Kit", 306, 210)),
		("u", ("Ursula", 240, 135)), ("r", ("Rita", 106, 80)), ("w", ("Wendy", 200, 175)),
	])
	minRate = 75
	maxRate = 600

	@classmethod
	def check(cls):
		return os.path.isfile(DLL) and os.path.isfile(HOST)

	def __init__(self):
		super().__init__()
		self._voice = "p"
		self._pitchPct = 50
		self._inflectionPct = 50
		self._rate = 180
		self._volume = 100
		self._pauses = True
		self._stopping = False
		self._lock = threading.Lock()
		startupinfo = subprocess.STARTUPINFO()
		startupinfo.dwFlags |= subprocess.STARTF_USESHOWWINDOW
		self._proc = subprocess.Popen(
			[HOST, DLL], cwd=HERE, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
			bufsize=0, startupinfo=startupinfo, creationflags=subprocess.CREATE_NO_WINDOW,
		)
		kind, payload = self._readFrame()
		if kind != b"R":
			self._proc.kill()
			raise RuntimeError("DECtalk did not start: %r" % payload)
		self._sampleRate = struct.unpack("<I", payload)[0]
		self._player = nvwave.WavePlayer(1, self._sampleRate, 16, outputDevice=_outputDevice())
		self._audio = bytearray()
		self._reader = threading.Thread(target=self._readLoop, name="DECtalk reader", daemon=True)
		self._reader.start()

	# --- pipe to dthost.exe ---
	def _readExact(self, n):
		data = b""
		while len(data) < n:
			chunk = self._proc.stdout.read(n - len(data))
			if not chunk:
				raise EOFError
			data += chunk
		return data

	def _readFrame(self):
		kind = self._readExact(1)
		size = struct.unpack("<I", self._readExact(4))[0]
		return kind, (self._readExact(size) if size else b"")

	def _send(self, kind, data=b""):
		with self._lock:
			self._proc.stdin.write(kind + struct.pack("<I", len(data)) + data)

	def _readLoop(self):
		try:
			while True:
				kind, payload = self._readFrame()
				if kind == b"K":
					self._audio.clear()
					self._stopping = False
				elif self._stopping:
					continue
				elif kind == b"A":
					self._audio += payload
					if len(self._audio) >= FEED_BYTES:
						self._player.feed(bytes(self._audio))
						self._audio.clear()
				elif kind == b"I":
					index = struct.unpack("<I", payload)[0]
					if index == END_MARK:
						if self._audio:
							self._player.feed(bytes(self._audio))
							self._audio.clear()
						self._player.idle()
						if not self._stopping:
							synthDoneSpeaking.notify(synth=self)
					else:
						audio = bytes(self._audio)
						self._audio.clear()
						onDone = lambda i=index: synthIndexReached.notify(synth=self, index=i)
						if audio:
							self._player.feed(audio, onDone=onDone)
						else:
							self._player.feed(None, 0, onDone=onDone)
		except (EOFError, OSError, ValueError):
			pass
		except Exception:
			log.error("DECtalk reader", exc_info=True)

	# --- speech ---
	def _prefix(self):
		parts = ["[:n%s]" % self._voice, "[:rate %d]" % self._rate,
			"[:skip none][:mode spell off][:punctuation some]"]
		if self._pitchPct != 50:
			parts.append("[:dv ap %d]" % self._ap())
		if self._inflectionPct != 50:
			parts.append("[:dv pr %d]" % min(250, self._pr()))
		parts.append("[:period -380][:comma -40]" if self._pauses else "[:period 0][:comma 0]")
		return parts

	def speak(self, speechSequence):
		text = self._prefix()
		for item in speechSequence:
			if isinstance(item, str):
				text.append(item)
			elif isinstance(item, IndexCommand):
				text.append("[:index mark %d]" % item.index)
			elif isinstance(item, CharacterModeCommand):
				text.append("[:mode spell %s]" % ("on" if item.state else "off"))
			elif isinstance(item, PitchCommand):
				multiplier = getattr(item, "multiplier", 1) or 1
				text.append("[:dv ap %d]" % max(50, min(350, int(round(self._ap() * multiplier)))))
			elif isinstance(item, SpeechCommand):
				log.debugWarning("Unsupported speech command: %s" % item)
		text.append(" [:index reply %d]" % END_MARK)
		self._send(b"S", " ".join(text).encode("latin-1", "replace"))

	def cancel(self):
		self._stopping = True
		self._send(b"C")
		self._player.stop()

	def pause(self, switch):
		self._player.pause(switch)

	def terminate(self):
		try:
			self._stopping = True
			self._send(b"Q")
			self._proc.stdin.close()
			self._proc.wait(3)
		except Exception:
			self._proc.kill()
		self._player.close()

	# --- settings ---
	def _ap(self):
		return int(round(self._voices[self._voice][1] * 2 ** ((self._pitchPct - 50) / 50)))

	def _pr(self):
		return int(round(self._voices[self._voice][2] * self._inflectionPct / 50))

	def _get_rate(self):
		return self._paramToPercent(self._rate, self.minRate, self.maxRate)

	def _set_rate(self, value):
		self._rate = self._percentToParam(value, self.minRate, self.maxRate)

	def _get_pitch(self):
		return self._pitchPct

	def _set_pitch(self, value):
		self._pitchPct = value

	def _get_inflection(self):
		return self._inflectionPct

	def _set_inflection(self, value):
		self._inflectionPct = value

	def _get_volume(self):
		return self._volume

	def _set_volume(self, value):
		self._volume = value
		self._player.setVolume(all=value / 100)

	def _get_pauses(self):
		return self._pauses

	def _set_pauses(self, value):
		self._pauses = value

	def _get_voice(self):
		return self._voice

	def _set_voice(self, value):
		if value in self._voices:
			self._voice = value

	def _get_availableVoices(self):
		return OrderedDict((k, synthDriverHandler.VoiceInfo(k, v[0])) for k, v in self._voices.items())
