/*****************************************************************************
** $Source: /cygdrive/d/Private/_SVNROOT/bluemsx/blueMSX/Src/Memory/RomLoader.c,v $
**
** $Revision: 1.6 $
**
** $Date: 2008-03-30 18:38:42 $
**
** More info: http://www.bluemsx.com
**
** Copyright (C) 2003-2006 Daniel Vik
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
** 
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**
******************************************************************************
*/
#include "RomLoader.h"
#ifndef TARGET_GNW
#include "ziphelper.h"
#elif !defined(LINUX_EMU)
#include "odroid_overlay.h"
#include "gw_malloc.h"
#include "rg_storage.h"
#include "rg_utils.h"
#include "main_msx.h"
#endif
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// PacketFileSystem.h Need to be included after all other includes
#include "PacketFileSystem.h"

UInt8* romLoad(const char *fileName, const char *fileInZipFile, int *size)
{
#if !defined(TARGET_GNW) || defined (LINUX_EMU)
    UInt8* buf = NULL;
    FILE *file;

    if (fileName == NULL || strlen(fileName) == 0) {
        goto error;
    }

#ifndef LINUX_EMU
    if (fileInZipFile != NULL && strlen(fileInZipFile) == 0) {
        fileInZipFile = NULL;
    }

    if (fileInZipFile != NULL) {
        buf = zipLoadFile(fileName, fileInZipFile, size);
        if (buf == NULL)
           goto error;
        return buf;
    }
#endif

    file = fopen(fileName, "rb");
    if (file == NULL) {
        goto error;
    }

    fseek(file, 0, SEEK_END);
    *size = ftell(file);
    if (*size == 0) {
        fclose(file);
        return malloc(1);
    }

    fseek(file, 0, SEEK_SET);

    buf = malloc(*size);
    
    *size = fread(buf, 1, *size, file);
    fclose(file);

    return buf;

error:
#ifdef LINUX_EMU
    printf("!!!!!!! %s file not found\n",fileName);
#endif
    if (fileName && fileName[0])
      fflush(stdout);
    return NULL;
#else
    rg_stat_t stat = rg_storage_stat(fileName);
    if (stat.exists) {
        *size = (uint32_t)stat.size;
        // Store in flash if file is larger than 128KB or is a bios file
        if ((*size > 128*1024) || (strncmp(fileName, "/bios/", 6) == 0)) {
            /* B cancels the "Caching game…" pass and hot-boots the launcher.
             * Bridge falls back to the non-cancellable slot on old firmware. */
            uint8_t *data_pointer = odroid_overlay_cache_file_in_flash_cancellable(fileName, (uint32_t *)size, false);
            return data_pointer;
        } else {
#ifndef GNW_DISABLE_COMPRESSION
#if SD_CARD == 1
#error "Roms compression is not supported on SD Card"
#else
            uint32_t src_size = *size;
            const uint8_t *src;
            uint8_t *rom_data;
            rg_frogfs_get_file_data(fileName, &src, &src_size);

            // Decompress rom if needed
            *size = msx_getromdata(&rom_data,
                (uint8_t *)src,
                src_size,
                rg_extension(fileName));

            return (UInt8*)rom_data;
#endif
#else
            // Store in ram if file is 128KB or smaller
            uint8_t *data_pointer = ram_malloc(*size);
            if (data_pointer) {
                odroid_overlay_cache_file_in_ram(fileName, data_pointer);
            }
            return data_pointer;
#endif
        }
    } else {
        return NULL;
    }
#endif
}
