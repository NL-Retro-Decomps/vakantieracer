// What is drawn over the race. Original file: RED\Game\prog\Overlay.cpp.
//
// The checks and FatalError get the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00563a31
// _Ios_init

// GLOBAL: SPEL 0x00563a30
// _Wios_init

#include "../dxdraw/initlib.h"
#include "hud_inifiller.h"
#include "hud_utils.h"
#include "overlay.h"
#include "ovl_dashboard.h"
#include "ovl_portraits.h"
#include "ovl_requestors.h"
#include "ovl_statistics.h"
#include "ovl_waitscreen.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Overlay.cpp"

// GLOBAL: SPEL 0x00563998
CRaceOverlay g_overlay;

// SYNTHETIC: SPEL 0x0046a5d0
// ??0CRaceOverlay@@QAE@XZ

// FUNCTION: SPEL 0x0046a650
void CRaceOverlay::Init(int state)
{
    try
    {
        m_state = state;
        m_manager.Init();
        m_manager.SetColored(g_isHighColor != 0);
        m_manager.SetAlphaBlend(g_alphaBlending != 0);
        CHudIniFiller filler(&m_manager, std::string("overlay.ini"));
        filler.Fill();
    }
    catch (CHudException& exception)
    {
        FatalError(exception.GetText().c_str());
    }
    catch (...)
    {
        FatalError("Unknown error in CRaceOverlay::Init %s (%d)", SOURCE, 63);
    }
}

// FUNCTION: SPEL 0x0046a780
void CRaceOverlay::Exit()
{
    try
    {
        DeleteElements();
    }
    catch (CHudException& exception)
    {
        FatalError(exception.GetText().c_str());
    }
    catch (...)
    {
        FatalError("Unknown error in CRaceOverlay::Exit %s (%d)", SOURCE, 79);
    }
}

// FUNCTION: SPEL 0x0046a800
void CRaceOverlay::Render()
{
    try
    {
        UpdateElements();
        m_manager.Draw();
    }
    catch (CHudException& exception)
    {
        FatalError(exception.GetText().c_str());
    }
    catch (...)
    {
        FatalError("Unknown error in m_Manager.Render %s (%d)", SOURCE, 103);
    }
}

// FUNCTION: SPEL 0x0046a880
void CRaceOverlay::AddWaitScreen()
{
    try
    {
        COverlayElement* element = new COverlayWaitScreen(&m_manager);
        CheckPointer(element, std::string("Unable to create overlay element"), std::string(SOURCE), 120);
        element->Init();
        m_elements.Add(element);
    }
    catch (CHudException& exception)
    {
        FatalError(exception.GetText().c_str());
    }
    catch (...)
    {
        FatalError("%s (%d) Unknown error!", SOURCE, 132);
    }
}

// FUNCTION: SPEL 0x0046aa40
void CRaceOverlay::AddRaceElements()
{
    try
    {
        AddPortraits();
        AddStatistics();
        AddDashboard();
        AddRequestors();
    }
    catch (CHudException& exception)
    {
        FatalError(exception.GetText().c_str());
    }
    catch (...)
    {
        FatalError("%s (%d) Unknown error!", SOURCE, 151);
    }
}

// FUNCTION: SPEL 0x0046aad0
void CRaceOverlay::DeleteElements()
{
    int count = m_elements.Count();
    for (int i = 0; i < count; i++)
    {
        COverlayElement* element = m_elements[i];
        CheckPointer(element, std::string("Invalid element in element array"), std::string(SOURCE), 161);
        element->Exit();
        delete element;
        m_elements[i] = NULL;
    }
}

// FUNCTION: SPEL 0x0046ac60
void CRaceOverlay::AddPortraits()
{
    COverlayElement* element = new COverlayPortraits(&m_manager);
    CheckPointer(element, std::string("Unable to create overlay element"), std::string(SOURCE), 180);
    element->Init();
    m_elements.Add(element);
}

// FUNCTION: SPEL 0x0046ade0
void CRaceOverlay::AddStatistics()
{
    COverlayElement* element = new COverlayStatistics(&m_manager);
    CheckPointer(element, std::string("Unable to create overlay element"), std::string(SOURCE), 197);
    element->Init();
    m_elements.Add(element);
}

// FUNCTION: SPEL 0x0046af60
void CRaceOverlay::AddDashboard()
{
    COverlayDashboard* element = new COverlayDashboard(&m_manager);
    CheckPointer(element, std::string("Unable to create overlay element"), std::string(SOURCE), 207);
    element->Init();
    m_elements.Add(element);
}

// FUNCTION: SPEL 0x0046b0d0
void CRaceOverlay::AddRequestors()
{
    COverlayRequestors* element = new COverlayRequestors(&m_manager);
    CheckPointer(element, std::string("Unable to create overlay element"), std::string(SOURCE), 217);
    element->Init();
    m_elements.Add(element);
}

// FUNCTION: SPEL 0x0046b240
void CRaceOverlay::UpdateElements()
{
    int count = m_elements.Count();
    for (int i = 0; i < count; i++)
    {
        COverlayElement* element = m_elements[i];
        CheckPointer(element, std::string("Invalid element in element array"), std::string(SOURCE), 237);
        element->Update(m_state);
    }
}

// SYNTHETIC: SPEL 0x0046b3f0
// $CRT_CPP_Initializer

// SYNTHETIC: SPEL 0x0046b420
// ??1CRaceOverlay@@QAE@XZ

// TEMPLATE: SPEL 0x0046b470
// ?Clear@?$Container@PAVCOverlayElement@@@@UAEXXZ

// VTABLE: SPEL 0x004e0c30
// class Container<COverlayElement *>
