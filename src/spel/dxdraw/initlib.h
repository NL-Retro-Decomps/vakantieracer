// Messages. Both functions are in Davilex's dxdraw library; their names are ours.
#ifndef INITLIB_H
#define INITLIB_H

// Shows the message and stops the program.
// It does return for the compiler: code after a call is in the program.
void FatalError(const char* format, ...); // 0x00491620

// Writes a line to the log file, when logging is on.
void Log(const char* format, ...); // 0x00491470

#endif
