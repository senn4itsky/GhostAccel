// GhostAccel — Interception-based mouse acceleration
// Copyright (C) 2026 dj
// Licensed under the GNU General Public License v3.0 — see LICENSE.
// Based on InterAccel (povohat, KovaaK, Sidiouth, _m00se_), GNU GPL v3.
#include "ghostinterception.h"
#include "utils.h"
#include <windows.h>
#include <math.h>
#include <iostream>
#include <string.h>
#include <stdlib.h>

int main()
{
	InterceptionContext context;
	InterceptionDevice device;
	InterceptionStroke stroke;

	raise_process_priority();

	context = interception_create_context();
	if (!context) {
		printf("GhostAccel: the Interception driver is not loaded.\nInstall it from the '1. driver' folder and reboot.\n");
		return 1;
	}

	// interception_set_filter(context, interception_is_keyboard, INTERCEPTION_FILTER_KEY_DOWN | INTERCEPTION_FILTER_KEY_UP);
	interception_set_filter(context, interception_is_mouse, INTERCEPTION_FILTER_MOUSE_MOVE);


	int
		var_accelMode = 0;

	double
		frameTime_ms = 0,
		dx,
		dy,
		accelSens,
		rate,
		power,
		a,					//Taunty called it 'a' and I'm not creative
		b,					//var_accel/abs(a)
		carryX = 0,
		carryY = 0,
		reducedX = 0,
		reducedY = 0,
		var_sens = 1,
		var_accel = 0,
		var_senscap = 0,
		var_offset = 0,
		var_power = 2,
		var_preScaleX = 1,
		var_preScaleY = 1,
		var_postScaleX = 1,
		var_postScaleY = 1,
		var_angle = 0,
		var_angleSnap = 0,
		var_speedCap = 0,
		pi = 3.141592653589793238462643383279502884197169399375105820974944592307816406,
		hypot,
		angle,
		newangle,
		variableValue;

	bool debugOutput = 0, garbageFile = 0, sawStroke = 0;
	char variableName[24];
	COORD coord;

	HANDLE hConsole;
	hConsole = GetStdHandle(STD_OUTPUT_HANDLE);

	
	CONSOLE_FONT_INFOEX cfi;
	cfi.cbSize = sizeof cfi;
	cfi.nFont = 0;
	cfi.dwFontSize.X = 0;
	cfi.dwFontSize.Y = 14;
	cfi.FontFamily = FF_DONTCARE;
	cfi.FontWeight = FW_NORMAL;
	wcscpy_s(cfi.FaceName, LF_FACESIZE, L"Consolas");
	SetCurrentConsoleFontEx(hConsole, FALSE, &cfi);
	

	coord.X = 80;
	coord.Y = 25;
	SetConsoleScreenBufferSize(hConsole, coord);
	
	SMALL_RECT conSize;

	conSize.Left = 0;
	conSize.Top = 0;
	conSize.Right = coord.X - 1;
	conSize.Bottom = coord.Y - 1;

	SetConsoleWindowInfo(hConsole, TRUE, &conSize);

	SetConsoleTextAttribute(hConsole, 0x0f);
	printf("GhostAccel mouse acceleration\nCopyright (C) 2026 dj\nBased on InterAccel by povohat & KovaaK\n==============================================\n\n");
	SetConsoleTextAttribute(hConsole, 0x08);


	printf("Opening settings file...\n");


	// read variables once at runtime
	FILE *fp;

	if ((fp = fopen("settings.txt", "r")) == NULL) {
		SetConsoleTextAttribute(hConsole, 0x04);
		printf("* Cannot read from settings file. Using defaults.\n");
		SetConsoleTextAttribute(hConsole, 0x08);
	}
	else
	{
		char line[256];
		while (fgets(line, sizeof(line), fp) != NULL) {
			char *p = line;
			while (*p == ' ' || *p == '\t')
				++p;
			if (*p == '\0' || *p == '\r' || *p == '\n' || *p == '#' || *p == ';')
				continue;									// blank line or comment

			char *eq = strchr(p, '=');
			if (eq == NULL) {								// no '=' on the line
				garbageFile = 1;
				continue;
			}

			char *nameEnd = eq;								// trim trailing whitespace off the key
			while (nameEnd > p && (nameEnd[-1] == ' ' || nameEnd[-1] == '\t'))
				--nameEnd;
			*nameEnd = '\0';

			char *val = eq + 1;								// trim leading whitespace off the value
			while (*val == ' ' || *val == '\t')
				++val;
			char *valEnd = val;
			while (*valEnd != '\0' && *valEnd != ' ' && *valEnd != '\t' && *valEnd != '\r' && *valEnd != '\n')
				++valEnd;
			*valEnd = '\0';

			if (*p == '\0' || strlen(p) >= sizeof(variableName)) {
				garbageFile = 1;
				continue;
			}
			strcpy_s(variableName, sizeof(variableName), p);

			char *numEnd = NULL;
			variableValue = strtod(val, &numEnd);
			if (numEnd == val) {							// value is not a number
				garbageFile = 1;
				continue;
			}

			if (strcmp(variableName, "AccelMode") == 0)
			{
				var_accelMode = (int)variableValue;
				if (var_accelMode < 0)
					var_accelMode = 0;
				if (var_accelMode > 2)
					var_accelMode = 2;
			}
			else if (strcmp(variableName, "Sensitivity") == 0)
			{
				var_sens = variableValue;
				if (!(var_sens > 0)) {	// catches 0, negatives and NaN from "nan"/"inf"
					var_sens = 1;
					garbageFile = 1;
				}
			}
			else if (strcmp(variableName, "Acceleration") == 0)
			{
				var_accel = variableValue;
				if (!isfinite(var_accel) || var_accel < 0)
					var_accel = 0;
			}
			else if (strcmp(variableName, "SensitivityCap") == 0)
			{
				var_senscap = variableValue;
				if (!isfinite(var_senscap) || var_senscap < 0)
					var_senscap = 0;
			}
			else if (strcmp(variableName, "Offset") == 0)
			{
				var_offset = variableValue;
				if (!isfinite(var_offset))
					var_offset = 0;
			}
			else if (strcmp(variableName, "Power") == 0)
			{
				var_power = variableValue;
				if (!isfinite(var_power) || var_power < 0)
					var_power = 0;
			}
			else if (strcmp(variableName, "Pre-ScaleX") == 0)
			{
				var_preScaleX = variableValue;
				if (!isfinite(var_preScaleX))
					var_preScaleX = 1;
			}
			else if (strcmp(variableName, "Pre-ScaleY") == 0)
			{
				var_preScaleY = variableValue;
				if (!isfinite(var_preScaleY))
					var_preScaleY = 1;
			}
			else if (strcmp(variableName, "Post-ScaleX") == 0)
			{
				var_postScaleX = variableValue;
				if (!isfinite(var_postScaleX))
					var_postScaleX = 1;
			}
			else if (strcmp(variableName, "Post-ScaleY") == 0)
			{
				var_postScaleY = variableValue;
				if (!isfinite(var_postScaleY))
					var_postScaleY = 1;
			}
			else if (strcmp(variableName, "AngleAdjustment") == 0)
			{
				var_angle = variableValue;
				if (!isfinite(var_angle))
					var_angle = 0;
			}
			else if (strcmp(variableName, "AngleSnapping") == 0)
			{
				var_angleSnap = variableValue;
				if (!isfinite(var_angleSnap) || var_angleSnap < 0)
					var_angleSnap = 0;
			}
			else if (strcmp(variableName, "SpeedCap") == 0)
			{
				var_speedCap = variableValue;
				if (!isfinite(var_speedCap) || var_speedCap < 0)
					var_speedCap = 0;
			}
			else if (strcmp(variableName, "FancyOutput") == 0)
			{
				if (variableValue != 0) {
					debugOutput = 1;
				}
				
			}
			else
			{
				garbageFile = 1;
			}
		}

		fclose(fp);

	}

	if (garbageFile) {
		SetConsoleTextAttribute(hConsole, 0x04);
		printf("* Your settings.txt has garbage in it which is being ignored\n");
		SetConsoleTextAttribute(hConsole, 0x08);
	}

	printf("\nYour settings are:\n");

	SetConsoleTextAttribute(hConsole, 0x02);
	printf("AccelMode: %i\nSensitivity: %f\nAcceleration: %f\nSensitivity Cap: %f\nOffset: %f\nPower: %f\nPre-Scale: x:%f, y:%f\nPost-Scale: x:%f, y:%f\nAngle Correction: %f\nAngle Snapping: %f\nSpeed Cap: %f\n\n", var_accelMode, var_sens, var_accel, var_senscap, var_offset, var_power, var_preScaleX, var_preScaleY, var_postScaleX, var_postScaleY, var_angle, var_angleSnap, var_speedCap);
	SetConsoleTextAttribute(hConsole, 0x08);


	SetConsoleTextAttribute(hConsole, 0x4f);
	printf(" [CTRL+C] to QUIT ");
	SetConsoleTextAttribute(hConsole, 0x08);

	if (!debugOutput) {
		printf("\n\nSet 'FancyOutput = 1' in settings.txt for realtime data\n(debug use only: may result in some latency)");
	}
	

	LARGE_INTEGER frameTime, oldFrameTime, PCfreq;

	QueryPerformanceCounter(&oldFrameTime);
	QueryPerformanceFrequency(&PCfreq);
	
	//Pre-loop calculations
	a = var_senscap - var_sens;
	if (a < 0)
		a = 0;				// cap below base sens would make Natural mode subtract sensitivity (inverted mouse)
	b = (a == 0) ? 0 : var_accel / fabs(a);	// fabs, not abs: abs() truncates the double to int
	power = var_power - 1 < 0 ? 0 : var_power - 1;

	while (interception_receive(context, device = interception_wait(context), &stroke, 1) > 0)
	{
		sawStroke = 1;

		if (interception_is_mouse(device))
		{
			InterceptionMouseStroke &mstroke = *(InterceptionMouseStroke *)&stroke;

			if (!(mstroke.flags & INTERCEPTION_MOUSE_MOVE_ABSOLUTE)) {

				// figure out frametime
				QueryPerformanceCounter(&frameTime);
				frameTime_ms = (double) (frameTime.QuadPart - oldFrameTime.QuadPart) * 1000.0 / PCfreq.QuadPart;
				// clamp to a sane window: 0ms (strokes drained from the queue faster than
				// the performance counter ticks) would divide by zero below and send
				// inf/NaN deltas; >200ms is a stale frame
				if (frameTime_ms < 1)
					frameTime_ms = 1;
				if (frameTime_ms > 200)
					frameTime_ms = 200;

				// retrieve new mouse data
				dx = (double) mstroke.x;
				dy = (double) mstroke.y;

				// angle correction
				if (var_angle) {
					hypot = sqrt(dx*dx + dy*dy); // convert to polar
					angle = atan2(dy, dx);

					angle += (var_angle * pi / 180); // apply adjustment in radians

					dx = hypot * cos(angle); // convert back to cartesian
					dy = hypot * sin(angle);
				}

				// angle snapping
				if (var_angleSnap) {
					hypot = sqrt(dx*dx + dy*dy); // convert to polar
					newangle = angle = atan2(dy, dx);


					if (fabs(cos(angle)) < (var_angleSnap*pi / 180)) {	// test for vertical
						if (sin(angle) > 0) {
							newangle = pi / 2;
						}
						else {
							newangle = 3 * pi / 2;
						}
					}
					else
						if (fabs(sin(angle)) < (var_angleSnap*pi / 180)) {	// test for horizontal
							if (cos(angle) < 0) {
								newangle = pi;
							}
							else {
								newangle = 0;
							}
						}

					dx = hypot * cos(newangle); // convert back to cartesian
					dy = hypot * sin(newangle);

					if (debugOutput) {

						coord.X = 40;
						coord.Y = 14;
						SetConsoleCursorPosition(hConsole, coord);
						if (angle - newangle != 0) {
							SetConsoleTextAttribute(hConsole, 0x2f);
							printf("Snapped");
						}
						else {
							printf("       ");
						}
						SetConsoleTextAttribute(hConsole, 0x08);

					}
					

				}

				// apply pre-scale
				dx *= var_preScaleX;
				dy *= var_preScaleY;

				// apply speedcap
				if (var_speedCap) {
					rate = sqrt(dx*dx + dy*dy);

					if (debugOutput) {
						coord.X = 40;
						coord.Y = 15;
						SetConsoleCursorPosition(hConsole, coord);
					}

					if (rate >= var_speedCap) {
						dx *= var_speedCap / rate;
						dy *= var_speedCap / rate;
						if (debugOutput) {
							SetConsoleTextAttribute(hConsole, 0x2f);
							printf("Capped");
							SetConsoleTextAttribute(hConsole, 0x08);
						}
					}
					else {
						if (debugOutput) {
							printf("      ");
						}							
					}
				}

				// apply accel
				accelSens = var_sens;							// start with in-game sens so accel calc scales the same
				if (var_accel > 0) {
					rate = sqrt(dx*dx + dy*dy) / frameTime_ms;	// calculate velocity of mouse based on deltas
					rate -= var_offset;							// offset affects the rate that accel sees
					if (rate > 0) {
						switch (var_accelMode) {
						case 0:									//Original GhostAccel acceleration
							accelSens += pow((rate*var_accel), power);
							break;
						case 1:									//TauntyArmordillo's natural acceleration
							accelSens += a - (a * exp((-rate*b)));
							break;
						case 2:									//Natural Log acceleration
							accelSens += log((rate*var_accel) + 1);
							break;
						}
					}

					if (debugOutput) {
						coord.X = 40;
						coord.Y = 8;
						SetConsoleCursorPosition(hConsole, coord);
					}

					if (var_senscap > 0 && accelSens >= var_senscap) {
						accelSens = var_senscap;				// clamp post-accel sensitivity at senscap
						if (debugOutput) {
							SetConsoleTextAttribute(hConsole, 0x2f);
							printf("Capped");
						}
					}
					else {
						if (debugOutput) {
							printf("      ");
						}
					}

					if (debugOutput) {
						SetConsoleTextAttribute(hConsole, 0x08);
					}


				}
				accelSens /= var_sens;							// divide by in-game sens as game will multiply it out
				if (!isfinite(accelSens))						// belt and braces: never let inf/NaN reach the output
					accelSens = (var_senscap > var_sens) ? (var_senscap / var_sens) : 1;
				if (accelSens < 0)
					accelSens = 0;								// a negative multiplier would flip the axis
				dx *= accelSens;								// apply accel to horizontal
				dy *= accelSens;

				// apply post-scale
				dx *= var_postScaleX;
				dy *= var_postScaleY;

				// add remainder from previous cycle
				dx += carryX;
				dy += carryY;

				// reduce movement to whole number
				reducedX = round(dx);
				reducedY = round(dy);

				// remainder gets passed into next cycle
				carryX = dx - reducedX;
				carryY = dy - reducedY;

				if (debugOutput) {
					coord.X = 0;
					coord.Y = 20;
					SetConsoleCursorPosition(hConsole, coord);
					SetConsoleTextAttribute(hConsole, 0x08);
					printf("input    - X: %05d   Y: %05d\n", mstroke.x, mstroke.y);
					printf("output   - X: %05d   Y: %05d    accel sens: %.3f      \n", (int)reducedX, (int)reducedY, accelSens);
					printf("subpixel - X: %.3f   Y: %.3f    frame time: %.3f      ", carryX, carryY, frameTime_ms);
					SetConsoleTextAttribute(hConsole, 0x08);


					coord.X = 40;
					coord.Y = 7;
					SetConsoleCursorPosition(hConsole, coord);
					if (accelSens > 1) {
						SetConsoleTextAttribute(hConsole, 0x2f);
						printf("Accel +");
					}
					else if (accelSens < 1) {
						SetConsoleTextAttribute(hConsole, 0x4f);
						printf("Accel -");
					}
					else {
						printf("       ");
					}
					SetConsoleTextAttribute(hConsole, 0x08);

				}

				// output new counts
				if (reducedX > 32767) reducedX = 32767;	// the wire format is a short; never wrap
				if (reducedX < -32768) reducedX = -32768;
				if (reducedY > 32767) reducedY = 32767;
				if (reducedY < -32768) reducedY = -32768;
				mstroke.x = (int)reducedX;
				mstroke.y = (int)reducedY;

				oldFrameTime = frameTime;
			}

			interception_send(context, device, &stroke, 1);
		} 
	}

	interception_destroy_context(context);

	if (!sawStroke) {
		SetConsoleTextAttribute(hConsole, 0x04);
		printf("\n* The driver returned no mouse device. Install it from '1. driver' and reboot.\n");
		SetConsoleTextAttribute(hConsole, 0x08);
	}

	return 0;
}