/*
  Relent shields
  Lights set of WS2812 RGBW LEDs to re-enact the relient shields going down

https://github.com/mjt1701/Reliant.git

  My Matt Troha

*/

#include "Arduino.h"
#include <EEPROM.h>
#include <Adafruit_NeoPixel.h>

#include "global.h"
#include "LEDStrip.h"
#include "SoundPlayer.h"
#include "ButtonHandler.h"

// Volume settings
const uint8_t volMax = 30;
const unsigned long volumeHoldDelay = 750;
const unsigned long volumeRepeatDelay = 500;
const unsigned long volumeExitTimeout = 3500;

// Hardware objects
LEDStrip shieldLED(shieldDataPin, shieldLEDnum, SHIELD_LED_TYPE);
LEDStrip shipLED(shipDataPin, shipLEDnum, SHIP_LED_TYPE);
ButtonHandler button(buttonPin);
SoundPlayer sound(rxPin, txPin);

// Volume-mode tracking
bool volumeModeInitialized = false;
bool volumeButtonWasPressed = false;
bool volumeHoldStarted = false;

unsigned long volumePressStart = 0;
unsigned long lastVolumeRepeat = 0;
unsigned long lastVolumeInteraction = 0;

// Update the shield LEDs to show the current volume.
// Volume level and number of illuminated LEDs are identical.
void updateVolumeDisplay()
{
	shieldLED.clear();

	for (uint8_t i = 0; i < sound.getVolume(); i++)
	{
		shieldLED.setPixelColor(i, 0, 255, 0, 0);
	}
}

// Increase volume, wrapping from maximum back to zero.
void incrementVolume()
{
	uint8_t newVolume = sound.getVolume();

	if (newVolume >= volMax)
	{
		newVolume = 0;
	}
	else
	{
		newVolume++;
	}

	sound.setVolume(newVolume);
	updateVolumeDisplay();
}

// Initialize hardware and load saved volume.
void setup()
{
	sound.begin();

	Serial.begin(9600);
	Serial.println("Starting Program");

	shieldLED.begin(shieldMaxBright);
	shipLED.begin(shipMaxBright);

	// Startup indicator
	shieldLED.fillColor(
		shieldRedValue,
		shieldGreenValue,
		shieldBlueValue,
		shieldWhiteValue);

	shipLED.fillColor(
		shipRedValue,
		shipGreenValue,
		shipBlueValue,
		shipWhiteValue);

	delay(2000);

	shieldLED.clear();
	shipLED.clear();

	// Load saved volume. Use the default if EEPROM contains
	// a value outside the valid volume range.
	uint8_t savedVol = EEPROM.read(VOLUME_EEPROM_ADDR);

	if (savedVol > volMax)
	{
		savedVol = 15;
	}

	sound.setVolume(savedVol);
}

// Main program loop
void loop()
{
	button.update();

	// Read and clear button events once per loop.
	// Events that are not relevant to the current state are discarded.
	bool shortPressed = button.wasShortPressed();
	bool longPressed = button.wasLongPressed();
	bool veryLongPressed = button.wasVeryLongPressed();

	switch (shldState)
	{
	case initial:
	{
		shldState = buttonPressFile1;
		Serial.println(shldState);
		break;
	}

	// Standby:
	// Short press = segmented scenario
	// Long press = full scene
	// Very long press = volume control
	case buttonPressFile1:
	{
		if (veryLongPressed)
		{
			shldState = SET_VOLUME;
			Serial.println(shldState);
		}
		else if (longPressed)
		{
			shldState = fullScene;
			Serial.println(shldState);
		}
		else if (shortPressed)
		{
			shldState = playFile1;
			Serial.println(shldState);
		}

		break;
	}

	case playFile1:
	{
		shipLED.fillColor(
			shipRedValue,
			shipGreenValue,
			shipBlueValue,
			shipWhiteValue);

		sound.play(mp3File1);

		shldState = buttonPressFile2;
		Serial.println(shldState);
		break;
	}

	case buttonPressFile2:
	{
		if (shortPressed)
		{
			shldState = playFile2;
			Serial.println(shldState);
		}

		break;
	}

	case playFile2:
	{
		buttonPressTime = millis();

		sound.play(mp3File2);

		shldState = cueShieldsUp;
		Serial.println(shldState);
		break;
	}

	case cueShieldsUp:
	{
		if (millis() - buttonPressTime > mp3File2Delay)
		{
			shldState = shieldsUp;
			Serial.println(shldState);
		}

		break;
	}

	case shieldsUp:
	{
		if (ledNextTurnOffNum == shieldLEDnum)
		{
			ledNextTurnOffNum = 0;
			shldState = buttonPressFile3;
			Serial.println(shldState);
		}
		else if ((millis() - ledOffTime > ledOffDelay) ||
				 (ledNextTurnOffNum == 0))
		{
			shieldLED.setPixelColor(
				ledNextTurnOffNum,
				shieldRedValue,
				shieldGreenValue,
				shieldBlueValue,
				shieldWhiteValue);

			ledNextTurnOffNum++;
			ledOffTime = millis();
		}

		break;
	}

	case buttonPressFile3:
	{
		if (shortPressed)
		{
			shldState = playFile3;
			Serial.println(shldState);
		}

		break;
	}

	case playFile3:
	{
		buttonPressTime = millis();

		sound.play(mp3File3);

		shldState = cueShieldsDown;
		Serial.println(shldState);
		break;
	}

	case cueShieldsDown:
	{
		if (millis() - buttonPressTime > mp3File3_1Delay)
		{
			ledOffTime = millis();
			shldState = shieldsDown;
			Serial.println(shldState);
		}

		break;
	}

	case shieldsDown:
	{
		if (ledNextTurnOffNum == shieldLEDnum)
		{
			ledNextTurnOffNum = 0;
			shldState = cuePhaserFire;
			Serial.println(shldState);
		}
		else if ((millis() - ledOffTime > ledOffDelay) ||
				 (ledNextTurnOffNum == 0))
		{
			shieldLED.setPixelColor(
				ledNextTurnOffNum,
				0, 0, 0, 0);

			ledNextTurnOffNum++;
			ledOffTime = millis();
		}

		break;
	}

	case cuePhaserFire:
	{
		if (millis() - buttonPressTime > mp3File3_2Delay)
		{
			shldState = firePhasers;
			Serial.println(shldState);
		}

		break;
	}

	case firePhasers:
	{
		shipLED.flash();
		shipLED.flash();
		shipLED.flash();
		shipLED.flash();

		shldState = initial;
		Serial.println(shldState);
		break;
	}

	case fullScene:
	{
		// Temporary indication that full-scene mode was entered.
		shieldLED.setPixelColor(0, 0, 255, 0, 0);
		delay(2000);

		shieldLED.clear();

		// Return to standby until full-scene playback is implemented.
		shldState = initial;
		Serial.println(shldState);

		break;
	}

	case SET_VOLUME:
	{
		unsigned long now = millis();
		bool buttonIsPressed = button.isPressed();

		// Initialize volume mode.
		if (!volumeModeInitialized)
		{
			Serial.println("Entered SET_VOLUME mode");

			volumeModeInitialized = true;
			volumeButtonWasPressed = false;
			volumeHoldStarted = false;

			lastVolumeInteraction = now;

			updateVolumeDisplay();
		}

		// Detect the beginning of a button press.
		if (buttonIsPressed && !volumeButtonWasPressed)
		{
			volumeButtonWasPressed = true;
			volumePressStart = now;
			lastVolumeRepeat = now;
			volumeHoldStarted = false;

			lastVolumeInteraction = now;
		}

		// Handle a held button.
		if (buttonIsPressed)
		{
			if (!volumeHoldStarted &&
				(now - volumePressStart >= volumeHoldDelay))
			{
				incrementVolume();

				volumeHoldStarted = true;
				lastVolumeRepeat = now;
				lastVolumeInteraction = now;
			}
			else if (volumeHoldStarted &&
					 (now - lastVolumeRepeat >= volumeRepeatDelay))
			{
				incrementVolume();

				lastVolumeRepeat = now;
				lastVolumeInteraction = now;
			}
		}

		// Detect button release.
		if (!buttonIsPressed && volumeButtonWasPressed)
		{
			volumeButtonWasPressed = false;
			lastVolumeInteraction = now;

			// A short tap increments volume.
			// If holding already caused increments, do not
			// count the resulting short-press event again.
			if (!volumeHoldStarted && shortPressed)
			{
				incrementVolume();
				lastVolumeInteraction = now;
			}

			volumeHoldStarted = false;
		}

		// Exit after inactivity, but never while the button
		// is still being held.
		if (!buttonIsPressed &&
			(now - lastVolumeInteraction >= volumeExitTimeout))
		{
			Serial.println("Exiting SET_VOLUME mode");

			EEPROM.update(
				VOLUME_EEPROM_ADDR,
				sound.getVolume());

			shieldLED.clear();

			volumeModeInitialized = false;
			button.reset();

			shldState = initial;
		}

		break;
	}
	}
}
