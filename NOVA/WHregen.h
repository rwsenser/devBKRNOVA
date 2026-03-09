//*******************************************************************************
// MODULE:      WHregen.h
//
// AUTHOR:      Chris Scheers, Applied Synergy, Inc.
// CREATED:     14-Jul-2009
//              Produced for Wildhare Computer Systems, Inc. by Applied Synergy.
//
// COPYRIGHT:   Copyright 2009, Applied Synergy, Inc., All Rights Reserved.
//
// DESCRIPTION:
//
//  This file defines the common reGenerate/PCI driver structures and constants.
//
// MODIFICATION HISTORY:
//
//  Initial version.                                            14-Jul-2009 FCS
//
//*******************************************************************************

#ifndef _WHREGEN_H_
#define _WHREGEN_H_

#ifndef CTL_CODE
#include <winioctl.h>
#endif

#define IOCTL_WHREGEN_INFO  CTL_CODE(FILE_DEVICE_UNKNOWN,0x801,METHOD_BUFFERED,FILE_READ_ACCESS			   )
#define IOCTL_WHREGEN_P1P2  CTL_CODE(FILE_DEVICE_UNKNOWN,0x802,METHOD_BUFFERED,FILE_READ_ACCESS | FILE_WRITE_ACCESS)

#endif

//  WHregen interface GUID:  2dbe2235-0ccc-4d18-a0e7-41f3468aa880

DEFINE_GUID (GUID_INTERFACE_WHREGEN, 
    0x2dbe2235, 0x0ccc, 0x4d18, 0xa0, 0xe7, 0x41, 0xf3, 0x46, 0x8a, 0xa8, 0x80);
