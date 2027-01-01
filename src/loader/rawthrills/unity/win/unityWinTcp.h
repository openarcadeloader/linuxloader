#ifndef UNITY_WIN_TCP_H
#define UNITY_WIN_TCP_H

// With TCP input, Unity's own keyboard, mouse and pad reading off (after
// MH_Initialize, before MH_EnableHook); nothing without.
void unityWinTcpFilter(void);

#endif
