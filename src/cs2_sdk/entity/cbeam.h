/**
 * =============================================================================
 * CS2Fixes
 * Copyright (C) 2023-2026 Source2ZE
 * =============================================================================
 *
 * This program is free software; you can redistribute it and/or modify it under
 * the terms of the GNU General Public License, version 3.0, as published by the
 * Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License along with
 * this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#pragma once

#include "cbasemodelentity.h"

class CBeam : public CBaseModelEntity
{
public:
	DECLARE_SCHEMA_CLASS(CBeam);

	SCHEMA_FIELD(VectorWS, m_vecEndPos)
	SCHEMA_FIELD(float, m_flFrameRate)
    SCHEMA_FIELD(float, m_flHDRColorScale)
    SCHEMA_FIELD(float, m_flFireTime)
    SCHEMA_FIELD(float, m_flDamage)
    SCHEMA_FIELD(int, m_nNumBeamEnts)
    SCHEMA_FIELD(int, m_nBeamFlags)
    SCHEMA_FIELD(float, m_fWidth)
    SCHEMA_FIELD(float, m_fEndWidth)
    SCHEMA_FIELD(float, m_fFadeLength)
    SCHEMA_FIELD(float, m_fHaloScale)
    SCHEMA_FIELD(float, m_fAmplitude)
    SCHEMA_FIELD(float, m_fStartFrame)
    SCHEMA_FIELD(float, m_fSpeed)
    SCHEMA_FIELD(float, m_flFrame)
    SCHEMA_FIELD(bool, m_bTurnedOff)
    SCHEMA_FIELD(int, m_nDissolveType)

};