//========= Copyright Valve Corporation, All rights reserved. ============//
//
// Purpose:
//
//=============================================================================//


#include "cbase.h"

#include "ienginevgui.h"
#include <vgui_controls/ScrollBarSlider.h>
#include "vgui/ILocalize.h"
#include "vgui/ISurface.h"
#include "vgui/IInput.h"
#include "tf_controls.h"
#include "vgui_controls/TextImage.h"
#include "vgui_controls/PropertyPage.h"
#include "econ_item_system.h"
#include "iachievementmgr.h"
#include "clientmode_tf.h"
#include <vgui_controls/AnimationController.h>
#include <vgui_controls/ListPanel.h>
#include <vgui_controls/PanelListPanel.h>
#include <vgui_controls/Label.h>
#include <vgui_controls/Button.h>
#include <vgui_controls/MessageBox.h>
#include <vgui_controls/CheckButton.h>
#include <vgui_controls/ComboBox.h>
#include <vgui_controls/TextEntry.h>
#include <../common/GameUI/cvarslider.h>
#include "filesystem.h"
#include "hud_controlpointicons.h"
#include "achievementmgr.h"
#include "tf/tf_item_inventory.h"
#include "tf_hud_mainmenuoverride.h"

using namespace vgui;

wchar_t* LocalizeNumberWithToken( const char* pszLocToken, int nValue )
{
	static wchar_t wszOutString[ 256 ];
	wchar_t wszCount[ 16 ];
	_snwprintf( wszCount, ARRAYSIZE( wszCount ), L"%d", nValue );
	const wchar_t *wpszFormat = g_pVGuiLocalize->Find( pszLocToken );
	g_pVGuiLocalize->ConstructString_safe( wszOutString, wpszFormat, 1, wszCount );
	
	return wszOutString;
}

wchar_t* LocalizeNumberWithToken( const char* pszLocToken, int nValue1, int nValue2 )
{
	static wchar_t wszOutString[ 256 ];
	wchar_t wszCount1[ 16 ];
	wchar_t wszCount2[ 16 ];
	_snwprintf( wszCount1, ARRAYSIZE( wszCount1 ), L"%d", nValue1 );
	_snwprintf( wszCount2, ARRAYSIZE( wszCount2 ), L"%d", nValue2 );
	const wchar_t *wpszFormat = g_pVGuiLocalize->Find( pszLocToken );
	g_pVGuiLocalize->ConstructString_safe( wszOutString, wpszFormat, 2, wszCount1, wszCount2 );

	return wszOutString;
}

void GetPlayerNameForSteamID( wchar_t *wCharPlayerName, int nBufSizeBytes, const CSteamID &steamID )
{
	const char *pszName = steamapicontext->SteamFriends()->GetFriendPersonaName( steamID );
	V_UTF8ToUnicode( pszName, wCharPlayerName, nBufSizeBytes );
}

bool BGeneralPaintSetup( const Color& color )
{
	static int snWhiteTextureID = -1;
	if ( snWhiteTextureID == -1 )
	{
		snWhiteTextureID = vgui::surface()->CreateNewTextureID();
		vgui::surface()->DrawSetTextureFile( snWhiteTextureID, "vgui/white" , true, false);
		if (snWhiteTextureID == -1)
			return false;

	}

	vgui::surface()->DrawSetTexture( snWhiteTextureID );
	vgui::surface()->DrawSetColor( color );

	return true;
}

void DrawColoredCircle( float flXPos, float flYPos, float flRadius, const Color& color )
{
	if ( !BGeneralPaintSetup( color ) )
		return;

	// Create a circle by creating verts
	const int nNumSmallSegments = 20;
	const int nNumLargeSements = 50;
	int nNumSegments = RemapValClamped( flRadius, 50.f, 300.f, (float)nNumSmallSegments, (float)nNumLargeSements );

	surface()->DrawOutlinedCircle( flXPos, flYPos, flRadius, nNumSegments );
}

void DrawFilledColoredCircle( float flXPos, float flYPos, float flRadius, const Color& color )
{
	if ( !BGeneralPaintSetup( color ) )
		return;

	// Create a circle by creating verts
	const int nNumSmallSegments = 20;
	const int nNumLargeSements = 50;
	int nNumSegments = RemapValClamped( flRadius, 50.f, 300.f, (float)nNumSmallSegments, (float)nNumLargeSements );

	vgui::Vertex_t verts[ nNumLargeSements ];

	float invDelta = 2.0f * M_PI / nNumSegments;
	for ( int i = 0; i < nNumSegments; ++i )
	{
		float flRadians = i * invDelta;
		float ca = cos( flRadians );
		float sa = sin( flRadians );

		// Rotate it around the circle
		verts[i].m_Position.x = flXPos + (flRadius * ca);
		verts[i].m_Position.y = flYPos + (flRadius * sa);
		verts[i].m_TexCoord.x = 0.5f * (ca + 1.0f);
		verts[i].m_TexCoord.y = 0.5f * (sa + 1.0f);
	}

	surface()->DrawTexturedPolygon( nNumSegments, verts, false );
}

void DrawFilledColoredCircleSegment( float flXPos, float flYPos, float flRadiusOuter, float flRadiusInner, const Color& color, float flStartAngle, float flEndAngle, bool bCW /* = true */ )
{
	DrawFilledColoredCircleSegment( flXPos, flYPos, flRadiusOuter, flRadiusInner, color, flStartAngle, flEndAngle, flStartAngle, flEndAngle, bCW );
}

void DrawFilledColoredCircleSegment( float flXPos, float flYPos, float flRadiusOuter, float flRadiusInner, const Color& color, float flStartAngleOuter, float flEndAngleOuter, float flStartAngleInner, float flEndAngleInner, bool bCW /*= true*/ )
{
	if ( !BGeneralPaintSetup( color ) )
		return;

	if ( flEndAngleOuter < flStartAngleOuter )
	{
		flEndAngleOuter += 360.f;
	}

	if ( flEndAngleInner < flStartAngleInner )
	{
		flEndAngleInner += 360.f;
	}

	// Create a circle by creating verts
	const int nNumSmallSegments = 20;
	const int nNumLargeSements = 50;
	float flAngleDelta[2];
	flAngleDelta[ 0 ] = flEndAngleOuter - flStartAngleOuter;
	flAngleDelta[ 1 ] = flEndAngleInner - flStartAngleInner;

	//if ( flAngleDelta > 180.f )
	//{
	//	DrawFilledColoredCircleSegment( flXPos, flYPos, flRadiusOuter, flRadiusInner, color, flStartAngle, flStartAngle + 180.f, bCW );
	//	flStartAngle += 180.f;
	//	flAngleDelta -= 180.f;
	//}

	if ( !bCW )
	{
		flStartAngleOuter = flStartAngleOuter - flAngleDelta[ 0 ];
		flEndAngleOuter = flStartAngleOuter + flAngleDelta[ 0 ];

		flStartAngleInner = flStartAngleInner - flAngleDelta[ 1 ];
		flEndAngleInner = flStartAngleInner + flAngleDelta[ 1 ];
	}

	int nNumSegments = RemapValClamped( flRadiusOuter, 50.f, 300.f, (float)nNumSmallSegments, (float)nNumLargeSements );
	nNumSegments = RemapValClamped( Max( flAngleDelta[ 0 ], flAngleDelta[ 1 ] ), 1, 360, 1, nNumSegments );

	float flStartRadAngle[ 2 ];
	float flDeltaRadAngle[ 2 ];

	flStartRadAngle[ 0 ] = DEG2RAD(flStartAngleOuter);
	flDeltaRadAngle[ 0 ] = DEG2RAD(flAngleDelta[ 0 ]);
	flStartRadAngle[ 1 ] = DEG2RAD(flStartAngleInner);
	flDeltaRadAngle[ 1 ] = DEG2RAD(flAngleDelta[ 1 ]);

	vgui::Vertex_t verts[ 4 ];

	float invDelta[ 2 ] = { flDeltaRadAngle[ 0 ] / nNumSegments, flDeltaRadAngle[ 1 ] / nNumSegments };
	float fl90 = DEG2RAD( 90 );

	auto lambdaCompVerts = [&]( float flAngOuter, float flAngInner, vgui::Vertex_t& vert0, vgui::Vertex_t& vert1 )
	{
		float ca = cos( flAngOuter - fl90 );
		float sa = sin( flAngOuter - fl90 );

		// Rotate it around the circle
		vert0.m_Position.x = flXPos + (flRadiusOuter * ca);
		vert0.m_Position.y = flYPos + (flRadiusOuter * sa);
		vert0.m_TexCoord.x = 0.5f * (ca + 1.0f);
		vert0.m_TexCoord.y = 0.5f * (sa + 1.0f);

		ca = cos( flAngInner - fl90 );
		sa = sin( flAngInner - fl90 );

		vert1.m_Position.x = flXPos + (flRadiusInner * ca);
		vert1.m_Position.y = flYPos + (flRadiusInner * sa);
		vert1.m_TexCoord.x = 0.5f * (ca + 1.0f);
		vert1.m_TexCoord.y = 0.5f * (sa + 1.0f);
	};

	// Seed 2 and 3 so the loop below works
	lambdaCompVerts( flStartRadAngle[ 0 ], flStartRadAngle[ 1 ], verts[ 2 ], verts[ 3 ] ); 

	for ( int i = 0; i <= nNumSegments; ++i )
	{
		// Use the previous leading-edge verts as the start-edge verts for
		// the next section.
		verts[ 0 ] = verts[ 3 ];
		verts[ 1 ] = verts[ 2 ];
		// Compute the leading-edge verts
		lambdaCompVerts( flStartRadAngle[ 0 ] + i * invDelta[ 0 ],
						 flStartRadAngle[ 1 ] + i * invDelta[ 1 ],
						 verts[ 2 ], verts[ 3 ] );

		surface()->DrawTexturedPolygon( 4, verts, true );
	}
}

void BrigthenColor( Color& color, int nBrigthenAmount )
{
	color.SetColor( Min( 255, color.r() + nBrigthenAmount ),
					Min( 255, color.g() + nBrigthenAmount ),
					Min( 255, color.b() + nBrigthenAmount ),
					color.a() );
};

//-----------------------------------------------------------------------------
// Purpose: Tests a position for moving a tooltip panel and returns a score.
//			Returns how many pixels of the mouseover panel are covered by the 
//			tooltip panel.  A score of 0 is perfect.
//-----------------------------------------------------------------------------
int AttemptPositionTooltip( const tooltippos_t eTooltipPosition, 
							 Panel* pMouseOverPanel,
							 Panel *pToolTipPanel,
							 int &iXPos, 
							 int &iYPos )
{
	int iPanelX = pMouseOverPanel->GetXPos();
	int iPanelY = pMouseOverPanel->GetYPos();
	pMouseOverPanel->ParentLocalToScreen( iPanelX, iPanelY );

	switch ( eTooltipPosition )
	{
		case TTP_LEFT:
			iXPos = (iPanelX - pToolTipPanel->GetWide() + XRES(18));
			iYPos = iPanelY - YRES(7);
			break;
		case TTP_RIGHT: 
			iXPos = (iPanelX + pMouseOverPanel->GetWide() - XRES(20));
			iYPos = iPanelY - YRES(7);
			break;
		case TTP_LEFT_CENTERED:
			iXPos = (iPanelX - pToolTipPanel->GetWide()) - XRES(4);
			iYPos = (iPanelY - (pToolTipPanel->GetTall() * 0.5));
			break;
		case TTP_RIGHT_CENTERED:
			iXPos = (iPanelX + pMouseOverPanel->GetWide()) + XRES(4);
			iYPos = (iPanelY - (pToolTipPanel->GetTall() * 0.5));
			break;
		case TTP_ABOVE:
			iXPos = (iPanelX + (pMouseOverPanel->GetWide() * 0.5)) - (pToolTipPanel->GetWide() * 0.5);
			iYPos = (iPanelY - pToolTipPanel->GetTall() - YRES(4));
			break;
		case TTP_BELOW:
			iXPos = (iPanelX + (pMouseOverPanel->GetWide() * 0.5)) - (pToolTipPanel->GetWide() * 0.5);
			iYPos = (iPanelY + pMouseOverPanel->GetTall() + YRES(4));
			break;
	}

	int iScreenX, iScreenY;
	surface()->GetScreenSize( iScreenX, iScreenY );

	// Make sure the panel stays on screen
	iXPos = clamp( iXPos, 0, iScreenX - pToolTipPanel->GetWide() );
	iYPos = clamp( iYPos, 0, iScreenY - pToolTipPanel->GetTall() );

	// Detect how much overlap we have in X
	int nXMin = Max( iXPos, pMouseOverPanel->GetXPos() );
	int nXMax = Min( iXPos + pToolTipPanel->GetWide(), pMouseOverPanel->GetXPos() + pMouseOverPanel->GetWide() );
	int nXScore = Max( 0, nXMax - nXMin );

	// Detect overlap in Y
	int nYMin = Max( iYPos, pMouseOverPanel->GetYPos() );
	int nYMax = Min( iYPos + pToolTipPanel->GetTall(), pMouseOverPanel->GetYPos() + pMouseOverPanel->GetTall() );
	int nYScore = Max( 0, nYMax - nYMin );

	return nXScore + nYScore;
}

//-----------------------------------------------------------------------------
// Purpose: Takes a mouse over panel, a tooltip panel and a preferred position
//			and tries to move the tooltip into a nice position next to the
//			mouse over panel.
//-----------------------------------------------------------------------------
void PositionTooltip( const tooltippos_t ePreferredTooltipPosition, 
					  vgui::Panel* pMouseOverPanel,
					  vgui::Panel *pToolTipPanel )
{
	struct PosResult_t
	{
		int nScore;
		int nX;
		int nY;
	};
	PosResult_t arResults[ MAX_POSITIONS ];

	int nBestScore = INT_MAX;
	tooltippos_t eBestType = MAX_POSITIONS;

	float flAverageScore = 0;
	// Try all of the positions and score each by how much they overlap.
	for( int i=0; i < MAX_POSITIONS; ++i )
	{
		arResults[ i ].nScore = AttemptPositionTooltip( (tooltippos_t)i,
														pMouseOverPanel,
														pToolTipPanel,
														arResults[ i ].nX,
														arResults[ i ].nY );
		
		flAverageScore += arResults[ i ].nScore;
		// 0 is a perfect score.
		if ( arResults[ i ].nScore < nBestScore )
		{
			eBestType = (tooltippos_t)i;
			nBestScore = arResults[ i ].nScore;
		}
	}

	flAverageScore /= MAX_POSITIONS;

	Assert( eBestType != MAX_POSITIONS );
	// Go ahead and use their preferred if it's decent
	if( arResults[ ePreferredTooltipPosition ].nScore < ( flAverageScore / 2.f ) )
	{
		pToolTipPanel->SetPos( arResults[ ePreferredTooltipPosition ].nX,
							   arResults[ ePreferredTooltipPosition ].nY );
		return;
	}
	
	// Go with the best we've got
	pToolTipPanel->SetPos( arResults[ eBestType ].nX, arResults[ eBestType ].nY );
}

DECLARE_BUILD_FACTORY( CExCheckButton );
DECLARE_BUILD_FACTORY( CTFFooter );

//-----------------------------------------------------------------------------
// Purpose: Xbox-specific panel that displays button icons text labels
//-----------------------------------------------------------------------------
CTFFooter::CTFFooter( Panel *parent, const char *panelName ) : BaseClass( parent, panelName ) 
{
	SetVisible( true );
	SetAlpha( 0 );

	m_nButtonGap = 32;
	m_ButtonPinRight = 100;
	m_FooterTall = 80;

	m_ButtonOffsetFromTop = 0;
	m_ButtonSeparator = 4;
	m_TextAdjust = 0;

	m_bPaintBackground = false;
	m_bCenterHorizontal = true;

	m_szButtonFont[0] = '\0';
	m_szTextFont[0] = '\0';
	m_szFGColor[0] = '\0';
	m_szBGColor[0] = '\0';
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CTFFooter::~CTFFooter()
{
	ClearButtons();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFFooter::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	m_hButtonFont = pScheme->GetFont( ( m_szButtonFont[0] != '\0' ) ? m_szButtonFont : "GameUIButtons" );
	m_hTextFont = pScheme->GetFont( ( m_szTextFont[0] != '\0' ) ? m_szTextFont : "MenuLarge" );

	SetFgColor( pScheme->GetColor( m_szFGColor, Color( 255, 255, 255, 255 ) ) );
	SetBgColor( pScheme->GetColor( m_szBGColor, Color( 0, 0, 0, 255 ) ) );

	int x, y, w, h;
	GetParent()->GetBounds( x, y, w, h );
	SetBounds( x, h - m_FooterTall, w, m_FooterTall );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFFooter::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	// gap between hints
	m_nButtonGap = inResourceData->GetInt( "buttongap", 32 );
	m_ButtonPinRight = inResourceData->GetInt( "button_pin_right", 100 );
	m_FooterTall = inResourceData->GetInt( "tall", 80 );
	m_ButtonOffsetFromTop = inResourceData->GetInt( "buttonoffsety", 0 );
	m_ButtonSeparator = inResourceData->GetInt( "button_separator", 4 );
	m_TextAdjust = inResourceData->GetInt( "textadjust", 0 );

	m_bCenterHorizontal = ( inResourceData->GetInt( "center", 1 ) == 1 );
	m_bPaintBackground = ( inResourceData->GetInt( "paintbackground", 0 ) == 1 );

	// fonts for text and button
	Q_strncpy( m_szTextFont, inResourceData->GetString( "fonttext", "MenuLarge" ), sizeof( m_szTextFont ) );
	Q_strncpy( m_szButtonFont, inResourceData->GetString( "fontbutton", "GameUIButtons" ), sizeof( m_szButtonFont ) );

	// fg and bg colors
	Q_strncpy( m_szFGColor, inResourceData->GetString( "fgcolor", "White" ), sizeof( m_szFGColor ) );
	Q_strncpy( m_szBGColor, inResourceData->GetString( "bgcolor", "Black" ), sizeof( m_szBGColor ) );

	// clear the buttons because we're going to re-add them here
	ClearButtons();

	for ( KeyValues *pButton = inResourceData->GetFirstSubKey(); pButton != NULL; pButton = pButton->GetNextKey() )
	{
		const char *pNameButton = pButton->GetName();

		if ( !Q_stricmp( pNameButton, "button" ) )
		{
			// Add a button to the footer
			const char *pName = pButton->GetString( "name", "NULL" );
			const char *pText = pButton->GetString( "text", "NULL" );
			const char *pIcon = pButton->GetString( "icon", "NULL" );
			AddNewButtonLabel( pName, pText, pIcon );
		}
	}

	InvalidateLayout( false, true ); // force ApplySchemeSettings to run
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFFooter::AddNewButtonLabel( const char *name, const char *text, const char *icon )
{
	FooterButton_t *button = new FooterButton_t;

	button->bVisible = true;
	Q_strncpy( button->name, name, sizeof( button->name ) );

	// Button icons are a single character
	wchar_t *pIcon = g_pVGuiLocalize->Find( icon );
	if ( pIcon )
	{
		button->icon[0] = pIcon[0];
		button->icon[1] = '\0';
	}
	else
	{
		button->icon[0] = '\0';
	}

	// Set the help text
	wchar_t *pText = g_pVGuiLocalize->Find( text );
	if ( pText )
	{
		wcsncpy( button->text, pText, wcslen( pText ) + 1 );
	}
	else
	{
		button->text[0] = '\0';
	}

	m_Buttons.AddToTail( button );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFFooter::ShowButtonLabel( const char *name, bool show )
{
	for ( int i = 0; i < m_Buttons.Count(); ++i )
	{
		if ( !Q_stricmp( m_Buttons[ i ]->name, name ) )
		{
			m_Buttons[ i ]->bVisible = show;
			break;
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFFooter::PaintBackground( void )
{
	if ( !m_bPaintBackground )
		return;

	BaseClass::PaintBackground();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFFooter::Paint( void )
{
	// inset from right edge
	int wide = GetWide();

	// center the text within the button
	int buttonHeight = vgui::surface()->GetFontTall( m_hButtonFont );
	int fontHeight = vgui::surface()->GetFontTall( m_hTextFont );
	int textY = ( buttonHeight - fontHeight )/2 + m_TextAdjust;

	if ( textY < 0 )
	{
		textY = 0;
	}

	int y = m_ButtonOffsetFromTop;

	if ( !m_bCenterHorizontal )
	{
		// draw the buttons, right to left
		int x = wide - m_ButtonPinRight;

		vgui::Label label( this, "temp", L"" );
		for ( int i = m_Buttons.Count() - 1 ; i >= 0 ; --i )
		{
			FooterButton_t *pButton = m_Buttons[i];
			if ( !pButton->bVisible )
				continue;

			// Get the string length
			label.SetFont( m_hTextFont );
			label.SetText( pButton->text );
			label.SizeToContents();

			int iTextWidth = label.GetWide();

			if ( iTextWidth == 0 )
				x += m_nButtonGap;	// There's no text, so remove the gap between buttons
			else
				x -= iTextWidth;

			// Draw the string
			vgui::surface()->DrawSetTextFont( m_hTextFont );
			vgui::surface()->DrawSetTextColor( GetFgColor() );
			vgui::surface()->DrawSetTextPos( x, y + textY );
			vgui::surface()->DrawPrintText( pButton->text, wcslen( pButton->text ) );

			// Draw the button
			// back up button width and a little extra to leave a gap between button and text
			x -= ( vgui::surface()->GetCharacterWidth( m_hButtonFont, pButton->icon[0] ) + m_ButtonSeparator );
			vgui::surface()->DrawSetTextFont( m_hButtonFont );
			vgui::surface()->DrawSetTextColor( 255, 255, 255, 255 );
			vgui::surface()->DrawSetTextPos( x, y );
			vgui::surface()->DrawPrintText( pButton->icon, 1 );

			// back up to next string
			x -= m_nButtonGap;
		}
	}
	else
	{
		// center the buttons (as a group)
		int x = wide / 2;
		int totalWidth = 0;
		int i = 0;
		int nButtonCount = 0;

		vgui::Label label( this, "temp", L"" );

		// need to loop through and figure out how wide our buttons and text are (with gaps between) so we can offset from the center
		for ( i = 0; i < m_Buttons.Count(); ++i )
		{
			FooterButton_t *pButton = m_Buttons[i];

			if ( !pButton->bVisible )
				continue;

			// Get the string length
			label.SetFont( m_hTextFont );
			label.SetText( pButton->text );
			label.SizeToContents();

			totalWidth += vgui::surface()->GetCharacterWidth( m_hButtonFont, pButton->icon[0] );
			totalWidth += m_ButtonSeparator;
			totalWidth += label.GetWide();

			nButtonCount++; // keep track of how many active buttons we'll be drawing
		}

		totalWidth += ( nButtonCount - 1 ) * m_nButtonGap; // add in the gaps between the buttons
		x -= ( totalWidth / 2 );

		for ( i = 0; i < m_Buttons.Count(); ++i )
		{
			FooterButton_t *pButton = m_Buttons[i];

			if ( !pButton->bVisible )
				continue;

			// Get the string length
			label.SetFont( m_hTextFont );
			label.SetText( pButton->text );
			label.SizeToContents();

			int iTextWidth = label.GetWide();

			// Draw the icon
			vgui::surface()->DrawSetTextFont( m_hButtonFont );
			vgui::surface()->DrawSetTextColor( 255, 255, 255, 255 );
			vgui::surface()->DrawSetTextPos( x, y );
			vgui::surface()->DrawPrintText( pButton->icon, 1 );
			x += vgui::surface()->GetCharacterWidth( m_hButtonFont, pButton->icon[0] ) + m_ButtonSeparator;

			// Draw the string
			vgui::surface()->DrawSetTextFont( m_hTextFont );
			vgui::surface()->DrawSetTextColor( GetFgColor() );
			vgui::surface()->DrawSetTextPos( x, y + textY );
			vgui::surface()->DrawPrintText( pButton->text, wcslen( pButton->text ) );

			x += iTextWidth + m_nButtonGap;
		}
	}
}	

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFFooter::ClearButtons( void )
{
	m_Buttons.PurgeAndDeleteElements();
}

#define OPTIONS_DIR "cfg"
#define DEFAULT_OPTIONS_FILE OPTIONS_DIR "/user_default.scr"
#define DEFAULT_MOD_OPTIONS_FILE OPTIONS_DIR "/user_default_tfsolo.scr"
#define OPTIONS_FILE OPTIONS_DIR "/user.scr"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFAdvancedOptionsDialog::CTFAdvancedOptionsDialog(vgui::Panel *parent) : BaseClass(NULL, "TFAdvancedOptionsDialog")
{
	// Need to use the clientscheme (we're not parented to a clientscheme'd panel)
	vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/ClientScheme.res", "ClientScheme");
	SetScheme(scheme);
	SetProportional( true );

	m_pListPanel = new vgui::PanelListPanel( this, "PanelListPanel" );

	m_pList = NULL;

	m_pToolTip = new CTFTextToolTip( this );
	m_pToolTipEmbeddedPanel = new vgui::EditablePanel( this, "TooltipPanel" );
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled( false );
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled( false );
	m_pToolTip->SetEmbeddedPanel( m_pToolTipEmbeddedPanel );
	m_pToolTip->SetTooltipDelay( 0 );

	m_pDescription = new CInfoDescription();
	m_pDescription->InitFromFile( DEFAULT_MOD_OPTIONS_FILE );
	m_pDescription->InitFromFile( DEFAULT_OPTIONS_FILE );
	m_pDescription->InitFromFile( OPTIONS_FILE, false );
	m_pDescription->TransferCurrentValues( NULL );

// 	MoveToCenterOfScreen();
// 	SetSizeable( false );
// 	SetDeleteSelfOnClose( true );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFAdvancedOptionsDialog::~CTFAdvancedOptionsDialog()
{
	delete m_pDescription;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::ApplySchemeSettings( vgui::IScheme *pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings("resource/ui/TFAdvancedOptionsDialog.res");
	m_pListPanel->SetFirstColumnWidth( 0 );

	CreateControls();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::OnClose()
{
	BaseClass::OnClose();

	TFModalStack()->PopModal( this );
	MarkForDeletion();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *command - 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::OnCommand( const char *command )
{
	if ( !stricmp( command, "open_chat_filter_settings" ) )
	{
		if ( steamapicontext && steamapicontext->SteamFriends() )
		{
			switch ( GetUniverse() )
			{
			case k_EUniversePublic:
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "https://store.steampowered.com/account/preferences#CommunityContentPreferences" );
				break;
			case k_EUniverseBeta:
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "https://store.beta.steampowered.com/account/preferences#CommunityContentPreferences" );
				break;
			case k_EUniverseDev:
				steamapicontext->SteamFriends()->ActivateGameOverlayToWebPage( "https://localhost/store/account/preferences#CommunityContentPreferences" );
				break;
			}
		}
		return;
	}
	else if ( !stricmp( command, "Ok" ) )
	{
		// OnApplyChanges();
		SaveValues();
		OnClose();
		return;
	}
	else if ( !stricmp( command, "Close" ) )
	{
		OnClose();
		return;
	}
	else if ( !stricmp( command, "OpenOptionsDialog" ) )
	{
		OnClose();
		GetClientModeTFNormal()->GameUI()->SendMainMenuCommand( "OpenOptionsDialog" );
		return;
	}
	else if ( !stricmp( command, "resetmodprogress" ) )
	{
		OnClose();
		CHudMainMenuOverride* pMMOverride = (CHudMainMenuOverride*)( gViewPortInterface->FindPanelByName( PANEL_MAINMENUOVERRIDE ) );
		pMMOverride->OnCommand( "resetmodprogress" );
		return;
	}

	BaseClass::OnCommand( command );
}

void CTFAdvancedOptionsDialog::OnKeyCodeTyped(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if ( code == KEY_ESCAPE )
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodeTyped(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::OnKeyCodePressed(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if ( GetBaseButtonCode( code ) == KEY_XBUTTON_B || GetBaseButtonCode( code ) == STEAMCONTROLLER_B || GetBaseButtonCode( code ) == STEAMCONTROLLER_START )
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodePressed(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::GatherCurrentValues()
{
	if ( !m_pDescription )
		return;

	// OK
	CheckButton *pBox;
	TextEntry *pEdit;
	ComboBox *pCombo;
	CCvarSlider *pSlider;

	mpcontrol_t *pList;

	CScriptObject *pObj;
	CScriptListItem *pItem;

	char szValue[256];
	char strValue[ 256 ];

	pList = m_pList;
	while ( pList )
	{
		pObj = pList->pScrObj;

		if ( pObj->type == O_CATEGORY || pObj->type == O_BUTTON )
		{
			pList = pList->next;
			continue;
		}

		if ( !pList->pControl )
		{
			pObj->SetCurValue( pObj->defValue );
			pList = pList->next;
			continue;
		}

		switch ( pObj->type )
		{
		case O_BOOL:
			pBox = (CheckButton *)pList->pControl;
			sprintf( szValue, "%s", pBox->IsSelected() ? "1" : "0" );
			break;
		case O_NUMBER:
			pEdit = ( TextEntry * )pList->pControl;
			pEdit->GetText( strValue, sizeof( strValue ) );
			sprintf( szValue, "%s", strValue );
			break;
		case O_STRING:
			pEdit = ( TextEntry * )pList->pControl;
			pEdit->GetText( strValue, sizeof( strValue ) );
			sprintf( szValue, "%s", strValue );
			break;
		case O_LIST:
			{
				pCombo = (ComboBox *)pList->pControl;
				// pCombo->GetText( strValue, sizeof( strValue ) );
				int activeItem = pCombo->GetActiveItem();

				pItem = pObj->pListItems;
				//			int n = (int)pObj->fdefValue;

				while ( pItem )
				{
					if (!activeItem--)
						break;

					pItem = pItem->pNext;
				}

				if ( pItem )
				{
					sprintf( szValue, "%s", pItem->szValue );
				}
				else  // Couln't find index
				{
					//assert(!("Couldn't find string in list, using default value"));
					sprintf( szValue, "%s", pObj->defValue );
				}
				break;
			}
		case O_SLIDER:
			pSlider = ( CCvarSlider * )pList->pControl;
			sprintf( szValue, "%.2f", pSlider->GetSliderValue() );
			break;
		}

		// Remove double quotes and % characters
		UTIL_StripInvalidCharacters( szValue, sizeof(szValue) );

		V_strcpy_safe( strValue, szValue );

		pObj->SetCurValue( strValue );

		pList = pList->next;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::CreateControls()
{
	DestroyControls();

	// Go through desciption creating controls
	CScriptObject *pObj;

	pObj = m_pDescription->pObjList;

	// Build out the clan dropdown
	CScriptObject *pClanObj = m_pDescription->FindObject( "cl_clanid" );
	ISteamFriends *pFriends = steamapicontext->SteamFriends();
	if ( pFriends && pClanObj )
	{
		pClanObj->RemoveAndDeleteAllItems();
		int iGroupCount = pFriends->GetClanCount();
		pClanObj->AddItem( new CScriptListItem( "#Cstrike_ClanTag_None", "0" ) );
		for ( int k = 0; k < iGroupCount; ++ k )
		{
			CSteamID clanID = pFriends->GetClanByIndex( k );
			const char *pName = pFriends->GetClanName( clanID );
			const char *pTag = pFriends->GetClanTag( clanID );

			char id[12];
			Q_snprintf( id, sizeof( id ), "%d", clanID.GetAccountID() );
			pClanObj->AddItem( new CScriptListItem( CFmtStr( "%s (%s)", pTag, pName ), id ) );
		}
	}

	mpcontrol_t	*pCtrl;

	Button *pButton;
	CheckButton *pBox;
	TextEntry *pEdit;
	ComboBox *pCombo;
	CCvarSlider *pSlider;
	CScriptListItem *pListItem;

	Panel *objParent = m_pListPanel;

	IScheme *pScheme = scheme()->GetIScheme( GetScheme() );
	vgui::HFont hTextFont = pScheme->GetFont( "HudFontSmallestBold", true );
	Color tanDark = pScheme->GetColor( "TanDark", Color(255,0,0,255) );

	while ( pObj )
	{
		if ( pObj->type == O_OBSOLETE )
		{
			pObj = pObj->pNext;
			continue;
		}

		pCtrl = new mpcontrol_t( objParent, "mpcontrol_t" );
		pCtrl->type = pObj->type;

		// Force it to invalidate scheme now, so we can change color afterwards and have it persist
		pCtrl->InvalidateLayout( true, true );

		switch ( pCtrl->type )
		{
		case O_BOOL:
			pBox = new CheckButton( pCtrl, "DescCheckButton", pObj->prompt );
			pBox->SetSelected( pObj->fdefValue != 0.0f ? true : false );

			pCtrl->pControl = (Panel *)pBox;
			pBox->SetFont( hTextFont );

			pBox->InvalidateLayout( true, true );

			pBox->SetFgColor( tanDark );
			pBox->SetDefaultColor( tanDark, pBox->GetBgColor() );
			pBox->SetArmedColor( tanDark, pBox->GetBgColor() );
			pBox->SetDepressedColor( tanDark, pBox->GetBgColor() );
			pBox->SetSelectedColor( tanDark, pBox->GetBgColor() );
			pBox->SetHighlightColor( tanDark );
			pBox->GetCheckImage()->SetColor( tanDark );
			break;
		case O_STRING:
		case O_NUMBER:
			pEdit = new TextEntry( pCtrl, "DescTextEntry");
			pEdit->InsertString(pObj->defValue);
			pCtrl->pControl = (Panel *)pEdit;
			pEdit->SetFont( hTextFont );

			pEdit->InvalidateLayout( true, true );
			pEdit->SetBgColor( Color(0,0,0,255) );
			break;
		case O_LIST:
			{
				pCombo = new ComboBox( pCtrl, "DescComboBox", 5, false );

				// track which row matches the current value
				int iRow = -1;
				int iCount = 0;
				pListItem = pObj->pListItems;
				while ( pListItem )
				{
					if ( iRow == -1 && !Q_stricmp( pListItem->szValue, pObj->curValue ) )
						iRow = iCount;

					pCombo->AddItem( pListItem->szItemText, NULL );
					pListItem = pListItem->pNext;
					++iCount;
				}


				pCombo->ActivateItemByRow( iRow );

				pCtrl->pControl = (Panel *)pCombo;
				pCombo->SetFont( hTextFont );
			}
			break;
		case O_SLIDER:
			pSlider = new CCvarSlider( pCtrl, "DescSlider", "Test", pObj->fMin, pObj->fMax, pObj->cvarname, false );
			pCtrl->pControl = (Panel *)pSlider;
			break;
		case O_BUTTON:
			pButton = new CExButton( pCtrl, "DescButton", pObj->prompt, this, pObj->defValue );
			pButton->SetFont( hTextFont );
			pCtrl->pControl = (Panel *)pButton;
			break;
		case O_CATEGORY:
			pCtrl->SetBorder( pScheme->GetBorder("OptionsCategoryBorder") );
			break;
		default:
			break;
		}

		if ( pCtrl->type != O_BOOL && pCtrl->type != O_BUTTON )
		{
			pCtrl->pPrompt = new vgui::Label( pCtrl, "DescLabel", "" );
			pCtrl->pPrompt->SetContentAlignment( vgui::Label::a_west );
			pCtrl->pPrompt->SetTextInset( 5, 0 );
			pCtrl->pPrompt->SetText( pObj->prompt );
			pCtrl->pPrompt->SetFont( hTextFont );

			pCtrl->pPrompt->InvalidateLayout( true, true );

			if ( pCtrl->type == O_CATEGORY )
			{
				pCtrl->pPrompt->SetFont( pScheme->GetFont( "HudFontSmallBold", true ) );
				pCtrl->pPrompt->SetFgColor( pScheme->GetColor( "TanLight", Color(255,0,0,255) ) );
			}
			else
			{
				pCtrl->pPrompt->SetFgColor( tanDark );
			}
		}

		pCtrl->pScrObj = pObj;

		switch ( pCtrl->type )
		{
		case O_BOOL:
		case O_STRING:
		case O_NUMBER:
		case O_LIST:
		case O_BUTTON:
		case O_CATEGORY:
			pCtrl->SetSize( m_iControlW, m_iControlH );
			break;
		case O_SLIDER:
			pCtrl->SetSize( m_iSliderW, m_iSliderH + 10 );
			break;
		default:
			break;
		}

		// Hook up the tooltip, if the entry has one
		if ( pObj->tooltip && pObj->tooltip[0] )
		{
			if ( pCtrl->pPrompt )
			{
				pCtrl->pPrompt->SetTooltip( m_pToolTip, pObj->tooltip );
			}
			else
			{
				pCtrl->SetTooltip( m_pToolTip, pObj->tooltip );
				pCtrl->pControl->SetTooltip( m_pToolTip, pObj->tooltip );
			}
		}

		m_pListPanel->AddItem( NULL, pCtrl );

		// Link it in
		if ( !m_pList )
		{
			m_pList = pCtrl;
			pCtrl->next = NULL;
		}
		else
		{
			mpcontrol_t *p;
			p = m_pList;
			while ( p )
			{
				if ( !p->next )
				{
					p->next = pCtrl;
					pCtrl->next = NULL;
					break;
				}
				p = p->next;
			}
		}

		pObj = pObj->pNext;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::DestroyControls()
{
	mpcontrol_t *p, *n;

	p = m_pList;
	while ( p )
	{
		n = p->next;
		//
		if ( p->pControl )
		{
			p->pControl->MarkForDeletion();
			p->pControl = NULL;
		}
		if ( p->pPrompt )
		{
			p->pPrompt->MarkForDeletion();
			p->pPrompt = NULL;
		}
		delete p;
		p = n;
	}

	m_pList = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::SaveValues() 
{
	// Get the values from the controls:
	GatherCurrentValues();

	// Create the game.cfg file
	if ( m_pDescription )
	{
		FileHandle_t fp;

		// Add settings to config.cfg
		m_pDescription->WriteToConfig();

		g_pFullFileSystem->CreateDirHierarchy( OPTIONS_DIR );
		fp = g_pFullFileSystem->Open( OPTIONS_FILE, "wb" );
		if ( fp )
		{
			m_pDescription->WriteToScriptFile( fp );
			g_pFullFileSystem->Close( fp );
		}

		ConVarRef tf_oobe_multiplayer( "tf_oobe_multiplayer" );
		if ( !tf_oobe_multiplayer.GetBool() )
		{
			engine->ClientCmd_Unrestricted( "sv_use_steam_networking 0" );
			engine->ClientCmd_Unrestricted( "sv_lan 1" );
			engine->ClientCmd_Unrestricted( "tf_party_ignore_invites 1" );
			engine->ClientCmd_Unrestricted( "tf_party_join_request_mode 2" );
			engine->ClientCmd_Unrestricted( "sv_friends_only 1" );
			engine->ClientCmd_Unrestricted( "sv_allow_server_adverisement_to_master_server 0" );
		}
		else
		{
			engine->ClientCmd_Unrestricted( "sv_use_steam_networking 1" );
			engine->ClientCmd_Unrestricted( "sv_lan 0" );
			engine->ClientCmd_Unrestricted( "tf_party_ignore_invites 0" );
			engine->ClientCmd_Unrestricted( "tf_party_join_request_mode -1" );
			engine->ClientCmd_Unrestricted( "sv_friends_only 1" );
			engine->ClientCmd_Unrestricted( "sv_allow_server_adverisement_to_master_server 0" );
		}

		engine->ClientCmd_Unrestricted( "host_writeconfig" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAdvancedOptionsDialog::Deploy( void )
{
	SetVisible( true );
	MakePopup();
	MoveToFront();
	SetKeyBoardInputEnabled(true);
	SetMouseInputEnabled(true);
	TFModalStack()->PushModal( this );

	// Center it, keeping requested size
	int x, y, ww, wt, wide, tall;
	vgui::surface()->GetWorkspaceBounds( x, y, ww, wt );
	GetSize(wide, tall);
	SetPos(x + ((ww - wide) / 2), y + ((wt - tall) / 2));
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFTextToolTip::PerformLayout()
{
	if ( !ShouldLayout() )
		return;

	_isDirty = false;

	// Resize our text labels to fit.
	int iW = 0;
	int iH = 0;
	for (int i = 0; i < m_pEmbeddedPanel->GetChildCount(); i++)
	{
		vgui::Label *pLabel = dynamic_cast<vgui::Label*>( m_pEmbeddedPanel->GetChild(i) );
		if ( !pLabel )
			continue;

		// Only checking to see if we have any text
		char szTmp[2];
		pLabel->GetText( szTmp, sizeof(szTmp) );
		if ( !szTmp[0] )
			continue;

		int iLX, iLY;
		pLabel->GetPos( iLX, iLY );

		int nMaxWide = m_nMaxWide > 0 ? m_nMaxWide : m_pEmbeddedPanel->GetWide() - (iLX * 2);
		pLabel->GetTextImage()->ResizeImageToContentMaxWidth( nMaxWide  );
		pLabel->SizeToContents();
		int nNewWide = Min( nMaxWide, pLabel->GetWide() + (iLX * 2) );
		pLabel->SetWide( nNewWide );
		pLabel->InvalidateLayout(true);

		int iX, iY;
		pLabel->GetPos( iX, iY );
		iW = MAX( iW, ( pLabel->GetWide() + (iX * 2) ) );

		if ( iH == 0 )
		{
			iH += MAX( iH, pLabel->GetTall() + (iY * 2) );
		}
		else
		{
			iH += MAX( iH, pLabel->GetTall() );
		}
	}
	m_pEmbeddedPanel->SetSize( iW, iH );

	m_pEmbeddedPanel->SetVisible(true);

	PositionWindow( m_pEmbeddedPanel );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFTextToolTip::PositionWindow( Panel *pTipPanel )
{
	int iTipW, iTipH;
	pTipPanel->GetSize( iTipW, iTipH );

	int cursorX, cursorY;
	input()->GetCursorPos(cursorX, cursorY);

	int px, py, wide, tall;
	ipanel()->GetAbsPos( m_pEmbeddedPanel->GetParent()->GetVPanel(), px, py );
	m_pEmbeddedPanel->GetParent()->GetSize(wide, tall);

	if ( !m_pEmbeddedPanel->IsPopup() )
	{
		// Move the cursor into our parent space
		cursorX -= px;
		cursorY -= py;
	}

	if (wide - iTipW > cursorX)
	{
		cursorY += 20;
		// menu hanging right
		if (tall - iTipH > cursorY)
		{
			// menu hanging down
			pTipPanel->SetPos(cursorX, cursorY);
		}
		else
		{
			// menu hanging up
			pTipPanel->SetPos(cursorX, cursorY - iTipH - 20);
		}
	}
	else
	{
		// menu hanging left
		if (tall - iTipH > cursorY)
		{
			// menu hanging down
			pTipPanel->SetPos( Max( 0, cursorX - iTipW ), cursorY);
		}
		else
		{
			// menu hanging up
			pTipPanel->SetPos( Max( 0, cursorX - iTipW ), cursorY - iTipH - 20 );
		}
	}	
}

void CTFTextToolTip::ShowTooltip( Panel *pCurrentPanel )
{
	EditablePanel* pEditableCurrentPanel = dynamic_cast< EditablePanel* >( pCurrentPanel );
	if ( pEditableCurrentPanel )
	{
		KeyValues* pKVVariables = pEditableCurrentPanel->GetDialogVariables();
		const wchar_t *pwszTipText = pKVVariables->GetWString( "tiptext", NULL );
		if ( pwszTipText && *pwszTipText )
		{
			m_pEmbeddedPanel->SetDialogVariable( "tiptext", pwszTipText );
		}
	}

	BaseClass::ShowTooltip( pCurrentPanel );
}

static vgui::DHANDLE<CTFAdvancedOptionsDialog> g_pTFAdvancedOptionsDialog;
static vgui::DHANDLE<CTFModCreditsDialog> g_pTFModCreditsDialog;
static vgui::DHANDLE<CTFCustomMatchSettingsDialog> g_pTFCustomMatchSettingsDialog;
static vgui::DHANDLE<CTFCustomMatchMVMMissionDialog> g_pTFCustomMatchMVMMissionDialog;
static vgui::DHANDLE<CTFCustomMatchModeDialog> g_pTFCustomMatchModeDialog;
static vgui::DHANDLE<CTFCustomMatchMapDialog> g_pTFCustomMatchMapDialog;
static vgui::DHANDLE<CTFAchievementsDialog> g_pTFAchievementsDialog;
static vgui::DHANDLE<CTFOOBEDialog> g_pTFOOBEDialog;

//-----------------------------------------------------------------------------
// Purpose: Callback to open the game menus
//-----------------------------------------------------------------------------
void CL_OpenTFAdvancedOptionsDialog( const CCommand &args )
{
	if ( g_pTFAdvancedOptionsDialog.Get() == NULL )
	{
		g_pTFAdvancedOptionsDialog = vgui::SETUP_PANEL( new CTFAdvancedOptionsDialog( NULL ) );
	}

	g_pTFAdvancedOptionsDialog->Deploy();
}
void CL_OpenTFModCreditsDialog(const CCommand& args)
{
	if ( g_pTFModCreditsDialog.Get() == NULL )
	{
		g_pTFModCreditsDialog = vgui::SETUP_PANEL( new CTFModCreditsDialog( NULL, false ) );
	}

	g_pTFModCreditsDialog->Deploy();
}
void CL_OpenTFCustomMatchDialog(const CCommand& args)
{
	if ( g_pTFCustomMatchMapDialog.Get() == NULL )
	{
		g_pTFCustomMatchMapDialog = vgui::SETUP_PANEL( new CTFCustomMatchMapDialog( NULL ) );
	}

	g_pTFCustomMatchMapDialog->Deploy();
}
void CL_OpenTFAchievementsDialog(const CCommand& args)
{
	if ( g_pTFAchievementsDialog.Get() == NULL )
	{
		g_pTFAchievementsDialog = vgui::SETUP_PANEL( new CTFAchievementsDialog( NULL, false ) );
	}

	g_pTFAchievementsDialog->Deploy();
}
void CL_OpenTFOOBEDialog(const CCommand& args)
{
	if ( g_pTFOOBEDialog.Get() == NULL )
	{
		g_pTFOOBEDialog = vgui::SETUP_PANEL( new CTFOOBEDialog( NULL ) );
	}

	g_pTFOOBEDialog->Deploy();
}

// the console commands
static ConCommand opentf2options( "opentf2options", &CL_OpenTFAdvancedOptionsDialog, "Displays the Advanced Options dialog." );
static ConCommand openmodcredits( "openmodcredits", &CL_OpenTFModCreditsDialog, "Displays the mod credits dialog." );
static ConCommand opencustommatch( "opencustommatch", &CL_OpenTFCustomMatchDialog, "Displays the custom match dialog." );
static ConCommand openachievements( "openachievements", &CL_OpenTFAchievementsDialog, "Displays the achievements dialog." );
static ConCommand opentf2oobe( "opentf2oobe", &CL_OpenTFOOBEDialog, "Displays the OOBE dialog." );

//-----------------------------------------------------------------------------
// Purpose: A scroll bar that can have specified width
//-----------------------------------------------------------------------------
class CExScrollBar : public ScrollBar
{
	DECLARE_CLASS_SIMPLE( CExScrollBar, ScrollBar );
public:

	CExScrollBar( Panel *parent, const char *name, bool bVertical )
		: ScrollBar( parent, name, bVertical )
	{}
	
	virtual void ApplySchemeSettings( IScheme *pScheme ) OVERRIDE
	{
		// Deliberately skip ScrollBar
		Panel::ApplySchemeSettings( pScheme );
	}
};

DECLARE_BUILD_FACTORY( CExScrollingEditablePanel );

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CExScrollingEditablePanel::CExScrollingEditablePanel( Panel *pParent, const char *pszName )
	: EditablePanel( pParent, pszName )
	, m_nLastScrollValue( 0 )
	, m_bUseMouseWheelToScroll( true )
{
	m_pScrollBar = new CExScrollBar( this, "ScrollBar", true );
	m_pScrollBar->SetAutoResize( PIN_TOPRIGHT, Panel::AUTORESIZE_DOWN, 0, 0, 0, 0 );
	m_pScrollBar->AddActionSignalTarget( this );
}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
CExScrollingEditablePanel::~CExScrollingEditablePanel()
{}

//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CExScrollingEditablePanel::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	KeyValues *pScrollbarKV = inResourceData->FindKey( "Scrollbar" );
	if ( pScrollbarKV )
	{
		m_pScrollBar->ApplySettings( pScrollbarKV );
	}

	m_bUseMouseWheelToScroll = inResourceData->GetBool( "allow_mouse_wheel_to_scroll", true );
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CExScrollingEditablePanel::OnSizeChanged( int newWide, int newTall )
{
	BaseClass::OnSizeChanged( newWide, newTall );

	int nDelta = m_nLastScrollValue;
	// Go through all our children and move them BACK into position
	int nNumChildren = GetChildCount();
	for ( int i=0; i < nNumChildren; ++i )
	{
		Panel* pChild = GetChild( i );

		if ( pChild == m_pScrollBar )
			continue;

		EditablePanel* pEditableChild = dynamic_cast< EditablePanel* >( pChild );
		if ( pEditableChild && pEditableChild->ShouldSkipAutoResize() )
			continue;

		int x,y;
		pChild->GetPos( x, y );

		pChild->SetPos( x, y - nDelta );
	}
}


//-----------------------------------------------------------------------------
// Purpose:
//-----------------------------------------------------------------------------
void CExScrollingEditablePanel::PerformLayout()
{
	BaseClass::PerformLayout();

	int nFurthestY = 0;

	// Go through all our children and find the lowest point on the lowest child
	// that we'd need to scroll to
	int nNumChildren = GetChildCount();
	for ( int i=0; i < nNumChildren; ++i )
	{
		Panel* pChild = GetChild( i );
	
		if ( pChild == m_pScrollBar )
			continue;

		// Skip panels that are pinned.  They'll move when their pin sibling moves
		if ( pChild->GetPinSibling().Get() != NULL )
			continue;

		int x,y,wide,tall;
		pChild->GetBounds( x, y, wide, tall );

		// Offset by our scroll value
		y += m_nLastScrollValue;

		if ( m_bRestrictWidth )
		{
			int nMaxWide = Min( x + wide, GetWide() - m_pScrollBar->GetWide() );
			pChild->SetWide( nMaxWide - x );
		}

		nFurthestY = Max( y + tall, nFurthestY );
	}

	int nMaxRange = nFurthestY + m_iBottomBuffer;
	m_pScrollBar->SetRange( 0, nMaxRange );
	m_pScrollBar->SetRangeWindow( GetTall() );

	OnScrollBarSliderMoved();
}

//-----------------------------------------------------------------------------
// Called when the scroll bar moves
//-----------------------------------------------------------------------------
void CExScrollingEditablePanel::OnScrollBarSliderMoved()
{
	// Figure out how far they just scrolled
	int nScrollAmount = m_pScrollBar->GetValue();
	int nDelta = nScrollAmount - m_nLastScrollValue;

	if ( nDelta == 0 )
		return;

	ShiftChildren( nDelta );

	m_nLastScrollValue = nScrollAmount;
}

void CExScrollingEditablePanel::ShiftChildren( int nDistance )
{
	// Go through all our children and move them 
	int nNumChildren = GetChildCount();
	for ( int i=0; i < nNumChildren; ++i )
	{
		Panel* pChild = GetChild( i );

		if ( pChild == m_pScrollBar )
			continue;

		int x,y;
		pChild->GetPos( x, y );

		pChild->SetPos( x, y - nDistance );
	}
}

//-----------------------------------------------------------------------------
// respond to mouse wheel events
//-----------------------------------------------------------------------------
void CExScrollingEditablePanel::OnMouseWheeled( int delta )
{
	if ( !m_bUseMouseWheelToScroll )
	{
		BaseClass::OnMouseWheeled( delta );
		return;
	}

	int val = m_pScrollBar->GetValue();
	val -= ( delta * m_iScrollStep );
	m_pScrollBar->SetValue( val );
}

DECLARE_BUILD_FACTORY( CScrollableList );
//-----------------------------------------------------------------------------
// Clearnup
//-----------------------------------------------------------------------------
CScrollableList::~CScrollableList()
{
	ClearAutoLayoutPanels();
}

void CScrollableList::PerformLayout()
{
	int nYpos = -m_nLastScrollValue;

	for( int i=0; i<m_vecAutoLayoutPanels.Count(); ++i )
	{
		LayoutInfo_t layout = m_vecAutoLayoutPanels[ i ];
		nYpos += layout.m_nGap;

		layout.m_pPanel->SetPos( layout.m_pPanel->GetXPos(), nYpos );

		nYpos += layout.m_pPanel->GetTall();
	}

	BaseClass::PerformLayout();
}

//-----------------------------------------------------------------------------
// Add a panel to the bottom
//-----------------------------------------------------------------------------
void CScrollableList::AddPanel( Panel* pPanel, int nGap )
{
	// We're the captain now
	pPanel->SetParent( this );
	pPanel->SetAutoDelete( false );

	auto idx = m_vecAutoLayoutPanels.AddToTail();
	LayoutInfo_t& layout = m_vecAutoLayoutPanels[ idx ];
	layout.m_pPanel = pPanel;
	layout.m_nGap = nGap;

	// Need to do a perform layout so we get sized correctly
	InvalidateLayout();
}

//-----------------------------------------------------------------------------
// Delete any panels we own
//-----------------------------------------------------------------------------
void CScrollableList::ClearAutoLayoutPanels()
{
	FOR_EACH_VEC( m_vecAutoLayoutPanels, i )
	{
		m_vecAutoLayoutPanels[ i ].m_pPanel->MarkForDeletion();
	}

	m_vecAutoLayoutPanels.Purge();
}


//-----------------------------------------------------------------------------
// 
//-----------------------------------------------------------------------------
CExpandablePanel::CExpandablePanel( Panel* pParent, const char* pszName ) 
	: vgui::EditablePanel( pParent, pszName )
	, m_bExpanded( false )
	, m_flAnimEndTime( 0.f )
	, m_flResizeTime( 0.f )
{}


//-----------------------------------------------------------------------------
// Set spcific collapsed state
//-----------------------------------------------------------------------------
void CExpandablePanel::SetCollapsed( bool bCollapsed, bool bInstant /*= false*/ )
{
	if ( bCollapsed == m_bExpanded )
	{
		ToggleCollapse();

		if ( bInstant )
		{
			m_flAnimEndTime = Plat_FloatTime();
		}
	}
}


//-----------------------------------------------------------------------------
// Toggle collapsed state
//-----------------------------------------------------------------------------
void CExpandablePanel::ToggleCollapse()
{
	m_bExpanded = !m_bExpanded;
	// Allow for quick bounce-back if they click while we're already animating
	float flEndTime = RemapValClamped( GetPercentAnimated(), 0.f, 1.f, 0.f, m_flResizeTime );
	m_flAnimEndTime = Plat_FloatTime() + flEndTime;

	OnToggleCollapse( m_bExpanded );
}

//-----------------------------------------------------------------------------
// Read in collapse direction
//-----------------------------------------------------------------------------
void CExpandablePanel::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	CUtlString strExpandDir( inResourceData->GetString( "expand_direction", "down" ) );
	if ( FStrEq( strExpandDir.Get(), "up" ) )
		m_eExpandDir = EXPAND_UP;
	if ( FStrEq( strExpandDir.Get(), "down" ) )
		m_eExpandDir = EXPAND_DOWN;
	if ( FStrEq( strExpandDir.Get(), "left" ) )
		m_eExpandDir = EXPAND_LEFT;
	if ( FStrEq( strExpandDir.Get(), "right" ) )
		m_eExpandDir = EXPAND_RIGHT;

	// This defaults to true.  REALLY this panel should be firing an action signal
	// when it resizes
	bInvalidateParentOnResize = inResourceData->GetBool( "invalidate_parent_on_resize", true );
}

//-----------------------------------------------------------------------------
// Toggle collapsed state
//-----------------------------------------------------------------------------
void CExpandablePanel::OnCommand( const char *command )
{
	if ( FStrEq( "toggle_collapse", command ) )
	{
		ToggleCollapse();

		return;
	}

	BaseClass::OnCommand( command );
}

//-----------------------------------------------------------------------------
// Do collapsing interpolation
//-----------------------------------------------------------------------------
void CExpandablePanel::OnThink()
{
	BaseClass::OnThink();

	float flTimeProgress = Gain( GetPercentAnimated(), 0.8f );
		
	const int& nStartHeight = m_bExpanded ? m_nCollapsedHeight : m_nExpandedHeight;
	const int& nEndHeight = m_bExpanded ? m_nExpandedHeight : m_nCollapsedHeight;
	int nCurrentHeight = RemapValClamped( flTimeProgress, 0.f, 1.f, nStartHeight, nEndHeight );

	if ( nCurrentHeight != GetDimension() )
	{
		SetDimension( nCurrentHeight );
		if ( bInvalidateParentOnResize )
		{
			Panel* pParent = GetParent();
			if ( pParent )
			{
				pParent->InvalidateLayout();
			}
		}
	}
}

int CExpandablePanel::GetDimension()
{
	switch( m_eExpandDir )
	{
	default:
	case EXPAND_UP:
	case EXPAND_DOWN:
		return GetTall();

	case EXPAND_LEFT:
	case EXPAND_RIGHT:
		return GetWide();
	}
}

void CExpandablePanel::SetDimension( int nNewValue )
{
	int nX, nY, nWide, nTall;
	GetBounds( nX, nY, nWide, nTall );

	switch( m_eExpandDir )
	{
		default:
		case EXPAND_UP:
			SetPos( nX, nY - ( nNewValue - nTall ) );
			// fall through
		case EXPAND_DOWN:
			SetTall( nNewValue );
			break;

		case EXPAND_LEFT:
			SetPos( nX - ( nNewValue - nWide ), nY );
			// fall through
		case EXPAND_RIGHT:
			SetWide( nNewValue );
	}
}

//-----------------------------------------------------------------------------
// Where we're at in our interpolation
//-----------------------------------------------------------------------------
float CExpandablePanel::GetPercentAnimated() const
{
	return RemapValClamped( Plat_FloatTime() - ( m_flAnimEndTime - m_flResizeTime ), 0.f, m_flResizeTime, 0.f, 1.f );
}

float CExpandablePanel::GetPercentExpanded() const
{
	return RemapValClamped( (float)const_cast< CExpandablePanel* >(this)->GetTall(), (float)m_nCollapsedHeight, (float)m_nExpandedHeight, 0.f, 1.f );
}

DECLARE_BUILD_FACTORY( CDraggableScrollingPanel );

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
CDraggableScrollingPanel::CDraggableScrollingPanel( Panel *pParent, const char *pszPanelname )
	: EditablePanel( pParent, pszPanelname )
	, m_iDragStartX( 0 )
	, m_iDragStartY( 0 )
	, m_iDragTotalDistance( 0 )
	, m_bDragging( false )
	, m_flZoom( 1.f )
{}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::ApplySettings( KeyValues *inResourceData )
{
	BaseClass::ApplySettings( inResourceData );

	FOR_EACH_VEC_BACK( m_vecChildOriginalData, i )
	{
		bool bFound = false;
		for( int j=0; j < GetChildCount(); ++j )
		{
			if ( m_vecChildOriginalData[ i ].m_pChild == GetChild( j ) )
			{
				bFound = true;
				break;
			}
		}

		if ( !bFound )
		{
			m_vecChildOriginalData.Remove( i );
		}
	}

	m_flMinZoom				= inResourceData->GetFloat( "min_zoom", 1.f );
	m_flMaxZoom				= inResourceData->GetFloat( "max_zoom", 2.f );
	m_flZoom				= inResourceData->GetFloat( "zoom", 1.f );
	m_flMouseWheelZoomRate	= inResourceData->GetFloat( "mouse_wheel_zoom_rate", 0.05f );

	m_iOriginalWide = GetWide();
	m_iOriginalTall = GetTall();

	SetZoomAmount( m_flZoom, GetWide() / 2, GetTall() /  2 );

	KeyValues* pKVPendingChildren = inResourceData->FindKey( "pending_children" );
	if ( pKVPendingChildren )
	{
		FOR_EACH_TRUE_SUBKEY( pKVPendingChildren, pKVChild )
		{
			auto& child = m_vecPendingChildren[ m_vecPendingChildren.AddToTail() ];
			child.m_strName			= pKVChild->GetString( "child_name" );
			child.m_ePinPosition	= (EPinPosition)pKVChild->GetInt( "pin", PIN_CENTER );
			child.m_bScaleWithZoom	= pKVChild->GetBool( "scale", true );
			child.m_bMoveWithDrag	= pKVChild->GetBool( "move", true );
		}

		if ( !m_vecPendingChildren.IsEmpty() )
		{
			vgui::ivgui()->AddTickSignal( GetVPanel(), 100 );
		}
	}
}

//-----------------------------------------------------------------------------
// Purpose: When a child is removed, remove the original data for that child
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::OnChildRemoved( Panel* pChild )
{
	BaseClass::OnChildRemoved( pChild );

	auto idx = m_vecChildOriginalData.FindPredicate( [ & ]( const ChildPositionInfo_t& other )
	{
		return other.m_pChild == pChild;
	} );

	m_vecChildOriginalData.Remove( idx );
}

//-----------------------------------------------------------------------------
// Purpose: Check if our pending children are loaded yer
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::OnTick()
{
	BaseClass::OnTick();

	if ( BCheckForPendingChildren() )
	{
		vgui::ivgui()->RemoveTickSignal( GetVPanel() );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Try to setup our pending children
//-----------------------------------------------------------------------------
bool CDraggableScrollingPanel::BCheckForPendingChildren()
{
	FOR_EACH_VEC_BACK( m_vecPendingChildren, i )
	{
		auto& child = m_vecPendingChildren[ i ];
		Panel* pChildPanel = FindChildByName( child.m_strName );
		if ( pChildPanel )
		{
			AddOrUpdateChild( pChildPanel, child.m_bScaleWithZoom, child.m_bMoveWithDrag, child.m_ePinPosition );
			m_vecPendingChildren.Remove( i );
		}
	}

	return m_vecPendingChildren.IsEmpty();
}

//-----------------------------------------------------------------------------
// Purpose: Remember where we started pressing
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::OnMousePressed( MouseCode code )
{
	input()->SetMouseCapture(GetVPanel());

	m_bDragging = true;
	m_iDragTotalDistance = 0;
	input()->GetCursorPosition( m_iDragStartX, m_iDragStartY );

	PostActionSignal( new KeyValues("DragStart") );
}

//-----------------------------------------------------------------------------
// Purpose: Done dragging
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::OnMouseReleased( MouseCode code )
{
	input()->SetMouseCapture( NULL );
	m_bDragging = false;
	PostActionSignal( new KeyValues( "DragStop", "dist", m_iDragTotalDistance ) );
}

//-----------------------------------------------------------------------------
// Purpose: Move the panel corresponding to mouse deltas
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::InternalCursorMoved( int x, int y )
{
	if ( !m_bDragging )
		return;

	// How far to go
	int nDeltaX = x - m_iDragStartX;
	int nDeltaY = y - m_iDragStartY;

	m_iDragTotalDistance += abs( nDeltaX );
	m_iDragTotalDistance += abs( nDeltaY );

	// Store where the mouse is now, so we can get the next delta
	m_iDragStartX = x;
	m_iDragStartY = y;

	int nNewX, nNewY;
	GetPos( nNewX, nNewY );

	// Move us, but keep us within parents bounds
	nNewX = clamp( nDeltaX + nNewX, -( GetWide() - GetParent()->GetWide() ), 0 );
	nNewY = clamp( nDeltaY + nNewY, -( GetTall() - GetParent()->GetTall() ), 0 );

	SetPos( nNewX, nNewY );

	// We moved.  Move children
	UpdateChildren();
}

//-----------------------------------------------------------------------------
// Purpose: Zoom based on how much the wheel was wheeled
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::OnMouseWheeled( int delta )
{
	int nXP, pYP;
	ipanel()->GetAbsPos(GetVParent(), nXP, pYP);

	int nXM, nYM;
	input()->GetCursorPosition( nXM, nYM );

	SetZoomAmount( m_flZoom + delta * m_flMouseWheelZoomRate, nXM - nXP, nYM - pYP );

	BaseClass::OnMouseWheeled(delta);
}

//-----------------------------------------------------------------------------
// Purpose: External slider movement
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::OnSliderMoved( KeyValues *pParams )
{
	Slider *pSlider = reinterpret_cast<Slider*>( const_cast<KeyValues*>(pParams)->GetPtr("panel") );
	if ( pSlider )
	{
		int nMin, nMax;
		pSlider->GetRange( nMin, nMax );
		SetZoomAmount( RemapVal( (float)pSlider->GetValue(), (float)nMin, (float)nMax, m_flMinZoom, m_flMaxZoom )
					 , GetParent()->GetWide() / 2.f
					 , GetParent()->GetTall() / 2.f );
	}
}

//-----------------------------------------------------------------------------
// Purpose: Zoom!  Make our children scale up and move into position.  We use
//			a zoom focus point that we zoom into so if the user uses the mouse
//			wheel to zoom in, the point under the cursor will be maintained
//			as they zoom.
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::SetZoomAmount( float flZoomAmount, int nXZoomFocus, int nYZoomFocus )
{
	float flNewZoom = clamp( flZoomAmount, m_flMinZoom, m_flMaxZoom );
	m_flZoom = flNewZoom;

	// Tell everyone we zoomed
	KeyValues *pParams = new KeyValues( "ZoomChanged" );
	pParams->SetFloat( "zoom", RemapVal( m_flZoom, m_flMinZoom, m_flMaxZoom, 0.f, 1.f ) );
	PostActionSignal( pParams );

	int nXPos, nYPos;
	GetPos( nXPos, nYPos );

	// Maintain focal point as we zoom in/out
	float flXZoomFocalPoint = float( nXZoomFocus - nXPos ) / GetWide();
	float flYZoomFocalPoint = float( nYZoomFocus - nYPos ) / GetTall();

	// Resize ourselves
	SetWide( m_flZoom * m_iOriginalWide );
	SetTall( m_flZoom * m_iOriginalTall );

	nXPos = ( flXZoomFocalPoint * GetWide() ) - nXZoomFocus;
	nYPos = ( flYZoomFocalPoint * GetTall() ) - nYZoomFocus;

	// Make sure we stay within bounds
	nXPos = clamp( -nXPos, -( GetWide() - GetParent()->GetWide() ), 0 );
	nYPos = clamp( -nYPos, -( GetTall() - GetParent()->GetTall() ), 0 );

	SetPos( nXPos, nYPos );

	// Update children since we scaled and possibly moved
	UpdateChildren();
}

const CDraggableScrollingPanel::ChildPositionInfo_t* CDraggableScrollingPanel::GetChildPositionInfo( const Panel* pChildPanel ) const
{
	auto idx =m_vecChildOriginalData.FindPredicate( [ & ]( const ChildPositionInfo_t& other )
	{
		return other.m_pChild == pChildPanel;
	} );

	if ( idx == m_vecChildOriginalData.InvalidIndex() )
		return NULL;

	return &m_vecChildOriginalData[ idx ];
}

//-----------------------------------------------------------------------------
// Purpose: Store the original size and position of children so we know how to
//			scale them up and down
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::AddOrUpdateChild( Panel* pChild, bool bScaleWithZoom, bool bMoveWithDrag, EPinPosition ePinPosition )
{
	// Check if we already have this panel and dont do anything if os
	auto idx = m_vecChildOriginalData.InvalidIndex();
	FOR_EACH_VEC( m_vecChildOriginalData, i )
	{
		if ( m_vecChildOriginalData[ i ].m_pChild == pChild )
		{
			idx = i;
			break;
		}
	}

	if ( idx == m_vecChildOriginalData.InvalidIndex() )
	{
		idx = m_vecChildOriginalData.AddToTail();
	}

	// Setup initial data
	ChildPositionInfo_t& info = m_vecChildOriginalData[ idx ];
	info.m_pChild = pChild;
	info.m_bScaleWithZoom = bScaleWithZoom;
	info.m_bMoveWithDrag = bMoveWithDrag;
	info.m_ePinPosition = ePinPosition;

	// Capture their settings now or do we have to wait?
	if ( pChild->IsLayoutInvalid() )
	{
		info.m_bWaitingForSettings = true;
	}
	else
	{
		CaptureChildSettings( pChild );
		UpdateChildren();
	}
}

//-----------------------------------------------------------------------------
// Purpose: See if we were waiting for a child to get their settings applied
//			before we added them as a managed child
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::OnChildSettingsApplied( KeyValues *pInResourceData, Panel *pChild )
{
	FOR_EACH_VEC( m_vecChildOriginalData, i )
	{
		ChildPositionInfo_t& info = m_vecChildOriginalData[ i ];
		if ( info.m_pChild == pChild && info.m_bWaitingForSettings )
		{
			info.m_bWaitingForSettings = false;
			CaptureChildSettings( pChild );
			return;
		}
	}
}

void CDraggableScrollingPanel::CaptureChildSettings( Panel* pChild )
{
	float flStartWide = GetWide() / m_flZoom;
	float flStartTall = GetTall() / m_flZoom;

	FOR_EACH_VEC( m_vecChildOriginalData, i )
	{
		if ( m_vecChildOriginalData[ i ].m_pChild == pChild )
		{
			ChildPositionInfo_t& info = m_vecChildOriginalData[ i ];
			switch ( info.m_ePinPosition )
			{
				case PIN_CENTER:
				{
					info.m_flX = ( pChild->GetXPos() + ( pChild->GetWide() / 2.f ) ) / flStartWide;
					info.m_flY = ( pChild->GetYPos() + ( pChild->GetTall() / 2.f ) ) / flStartTall;
				}
				break;

				case PIN_TOP_LEFT:
				{
					info.m_flX = pChild->GetXPos() / flStartWide;
					info.m_flY = pChild->GetYPos() / flStartTall;
				}
				break;

				case PIN_TOP_RIGHT:
				{
					info.m_flX = ( pChild->GetXPos() + pChild->GetWide() ) / flStartWide;
					info.m_flY =   pChild->GetYPos() / flStartTall;
				}
				break;

				case PIN_BOTTOM_LEFT:
				{
					info.m_flX =   pChild->GetXPos() / flStartWide;
					info.m_flY = ( pChild->GetYPos() + pChild->GetTall() ) / flStartTall;
				}
				break;

				case PIN_BOTTOM_RIGHT:
				{
					info.m_flX = ( pChild->GetXPos() + pChild->GetWide() ) / flStartWide;
					info.m_flY = ( pChild->GetYPos() + pChild->GetTall() ) / flStartTall;
				}
				break;
			}
			
			info.m_flWide = pChild->GetWide() / flStartWide;
			info.m_flTall = pChild->GetTall() / flStartTall;
			return;
		}
	}

	// Should've been captured above
	Assert( false );
}

//-----------------------------------------------------------------------------
// Purpose: Resize and reposition children based on zoom and drag offset
//-----------------------------------------------------------------------------
void CDraggableScrollingPanel::UpdateChildren()
{
	int nXPos, nYPos;
	GetPos( nXPos, nYPos );

	FOR_EACH_VEC( m_vecChildOriginalData, i )
	{
		ChildPositionInfo_t& child = m_vecChildOriginalData[ i ];

		if ( child.m_bWaitingForSettings )
		{
			CaptureChildSettings( child.m_pChild );
			child.m_bWaitingForSettings = false;
		}

		if ( child.m_bScaleWithZoom )
		{
			child.m_pChild->SetWide( child.m_flWide * GetWide() );
			child.m_pChild->SetTall( child.m_flTall * GetTall() );
		}

		if ( child.m_bMoveWithDrag )
		{
			switch ( child.m_ePinPosition )
			{
				case PIN_CENTER:
				{
					child.m_pChild->SetPos( ( child.m_flX * GetWide() ) - ( child.m_pChild->GetWide() / 2.f )
										  , ( child.m_flY * GetTall() ) - ( child.m_pChild->GetTall() / 2.f ) );
				}
				break;

				case PIN_TOP_LEFT:
				{
					child.m_pChild->SetPos( child.m_flX * GetWide()
										  , child.m_flY * GetTall() );
				}
				break;

				case PIN_TOP_RIGHT:
				{
					child.m_pChild->SetPos( ( child.m_flX * GetWide() ) - child.m_pChild->GetWide()
										  , ( child.m_flY * GetTall() ) );
				}
				break;

				case PIN_BOTTOM_LEFT:
				{
					child.m_pChild->SetPos( ( child.m_flX * GetWide() )
										  , ( child.m_flY * GetTall() ) - child.m_pChild->GetTall() );
				}
				break;

				case PIN_BOTTOM_RIGHT:
				{
					child.m_pChild->SetPos( ( child.m_flX * GetWide() ) - ( child.m_pChild->GetWide() )
										  , ( child.m_flY * GetTall() ) - ( child.m_pChild->GetTall() ) );
				}
				break;
			}

			
		}
	}
}

DECLARE_BUILD_FACTORY( CTFLogoPanel );
CTFLogoPanel::CTFLogoPanel( Panel *pParent, const char *pszPanelname )
	: BaseClass( pParent, pszPanelname )
{}

void CTFLogoPanel::PaintTFLogo( float flAngle, const Color& color ) const
{
	const float flTotalRadius = YRES( m_flRadius );
	// I did the math
	const float flOuterToInnerRatio = 0.35f;
	const float flInnerRadius = flTotalRadius * flOuterToInnerRatio;
	constexpr const float flNaturalTiltAngle = 6.7f;
	constexpr const float fl90 = DEG2RAD( 90 );

	// Vgui....
	const float flCenterX = const_cast< CTFLogoPanel* >( this )->GetWide() / 2.f;
	const float flCenterY = const_cast< CTFLogoPanel* >( this )->GetTall() / 2.f;


	auto lambdaDrawSegment = [&]( float flStartAngle, float flEndAngle )
	{
		// Rotate it around the circle
		float flX = flCenterX ;
		float flY = flCenterY ;

		float flMagicOuter = 6.f;
		float flMagicInner = flMagicOuter * ( 1.f / flOuterToInnerRatio );

		DrawFilledColoredCircleSegment( flX,
										flY,
										flTotalRadius,
										flInnerRadius,
										color,
										flStartAngle	+ flMagicOuter,
										flEndAngle		- flMagicOuter,
										flStartAngle	+ flMagicInner,
										flEndAngle		- flMagicInner,
										true );
	};

	

	lambdaDrawSegment( flNaturalTiltAngle + flAngle,
					   flNaturalTiltAngle + flAngle + 90 );

	lambdaDrawSegment( flNaturalTiltAngle + flAngle + 90,
					   flNaturalTiltAngle + flAngle + 180  );

	lambdaDrawSegment( flNaturalTiltAngle + flAngle + 180,
					   flNaturalTiltAngle + flAngle + 270 );

	lambdaDrawSegment( flNaturalTiltAngle + flAngle + 270,
					   flNaturalTiltAngle + flAngle + 360 );

}

void CTFLogoPanel::Paint()
{
	m_flOffsetAngle += gpGlobals->frametime * m_flVelocity;
	m_flOffsetAngle = fmodf( m_flOffsetAngle, 360.f );
	PaintTFLogo( m_flOffsetAngle, GetFgColor() );
	BaseClass::Paint();
}

#include "tf_matchmaking_dashboard_parent_manager.h"

class CScrollingIndicatorPanel : public EditablePanel
{
public:
	DECLARE_CLASS_SIMPLE( CScrollingIndicatorPanel , EditablePanel );
	CScrollingIndicatorPanel( const wchar* pwszText,
							  const char* pszSoundName,
							  float flDelay,
							  int nXTravel,
							  int nYTravel,
							  bool bPositive )
		: BaseClass( NULL, "Indicator" )
		, m_strSound( pszSoundName )
		, m_nXTravel( nXTravel )
		, m_nYTravel( nYTravel )
		, m_bPositive( bPositive )
	{
		vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/ClientScheme.res", "ClientScheme");
		SetProportional( true );
		SetScheme(scheme);

		LoadControlSettings( "resource/ui/XPSourcePanel.res" );
		GetMMDashboardParentManager()->AddPanel( this );
		SetMouseInputEnabled( false );

		PostMessage( GetVPanel(), new KeyValues( "Start" ), flDelay );
		PostMessage( GetVPanel(), new KeyValues( "End" ), flDelay + 3.5f );

		memset( m_wszBuff, 0, sizeof( m_wszBuff ) );

		if( pwszText )
		{
			SetText( pwszText );
		}

		SetAutoDelete( false );
	}

	virtual ~CScrollingIndicatorPanel()
	{
		GetMMDashboardParentManager()->RemovePanel( this );
	}

	virtual void ApplySchemeSettings( vgui::IScheme *pScheme ) OVERRIDE
	{
		BaseClass::ApplySchemeSettings( pScheme );

		
	}

	virtual void PerformLayout() OVERRIDE
	{
		BaseClass::PerformLayout();

		SetDialogVariable( "source", m_wszBuff );
	}

	MESSAGE_FUNC( Start, "Start" )
	{
		SetVisible( true );

		// Do starting stuff
		if ( g_pClientMode && g_pClientMode->GetViewport() && g_pClientMode->GetViewportAnimationController() )
		{
			g_pClientMode->GetViewportAnimationController()->StartAnimationSequence( this, m_bPositive ? "XPSourceShow_Positive" : "XPSourceShow_Negative", false );
			g_pClientMode->GetViewportAnimationController()->RunAnimationCommand( this, "xpos", GetXPos() + m_nXTravel, 0.f, 3.f, AnimationController::INTERPOLATOR_DEACCEL, 0, true, false );
			g_pClientMode->GetViewportAnimationController()->RunAnimationCommand( this, "ypos", GetYPos() + m_nYTravel, 0.f, 3.f, AnimationController::INTERPOLATOR_DEACCEL, 0, true, false );
		}

		if ( !m_strSound.IsEmpty() )
		{
			PlaySoundEntry( m_strSound );
		}
	}

	MESSAGE_FUNC( End, "End" )
	{
		// We're done!  Delete ourselves
		MarkForDeletion();
	}

	void SetText( const wchar* pwszText )
	{
		_snwprintf( m_wszBuff, ARRAYSIZE( m_wszBuff ), L"%ls", pwszText );
		InvalidateLayout();
	}

private:

	wchar m_wszBuff[ 256 ];
	CUtlString m_strSound;
	bool m_bPositive;
	int m_nXTravel = 0;
	int m_nYTravel = 0;
};

void CreateScrollingIndicator( int nXPos,
							   int nYPos,
							   const wchar* pwszText,
							   const char* pszSoundName,
							   float flDelay,
							   int nXTravel,
							   int nYTravel, 
							   bool bPositive )
{
	CScrollingIndicatorPanel* pPanel = new CScrollingIndicatorPanel( pwszText,
																	 pszSoundName,
																	 flDelay,
																	 nXTravel,
																	 nYTravel, 
																	 bPositive );
	pPanel->MakeReadyForUse();
	pPanel->SetPos( nXPos - pPanel->GetWide() / 2, nYPos );
}

//-----------------------------------------------------------------------------
// Purpose: A label that can have multiple fonts specified and will try to use
//			them in order specified, using the first one that fits.
//-----------------------------------------------------------------------------
class CAutoFittingLabel : public Label
{
	DECLARE_CLASS_SIMPLE( CAutoFittingLabel, Label );
public:

	CAutoFittingLabel( Panel *parent, const char *name )
		: Label( parent, name, (const char*)NULL )
		, m_mapColors( DefLessFunc( int ) )
	{}

	virtual void ApplySettings( KeyValues *inResourceData )
	{
		BaseClass::ApplySettings( inResourceData );
		vgui::IScheme *pScheme = scheme()->GetIScheme( GetScheme() );

		m_vecFonts.Purge();
		KeyValues *pFonts = inResourceData->FindKey( "fonts" );
		if ( pFonts )
		{
			//
			// Get all the fonts
			//
			
			// Old style
			FOR_EACH_TRUE_SUBKEY( pFonts, pFont )
			{
				const HFont& font = pScheme->GetFont( pFont->GetString( "font" ), true );
				m_vecFonts.AddToTail( font );			
			}

			// New style
			FOR_EACH_VALUE( pFonts, pValue )
			{
				const HFont& font = pScheme->GetFont( pValue->GetString(), true );
				m_vecFonts.AddToTail( font );			
			}
		}
		else
		{
			m_vecFonts.AddToTail( GetFont() );
		}

		m_mapColors.Purge();
		KeyValues* pKVColors = inResourceData->FindKey( "Colors" );
		if ( pKVColors )
		{
			FOR_EACH_VALUE( pKVColors, pKVColor )
			{
				m_mapColors.Insert( atoi( pKVColor->GetName() ) ,GetColor( pKVColor->GetString() ) );
			}
		}
	}

	virtual void PerformLayout()
	{
		BaseClass::PerformLayout();

		SetFont( m_vecFonts.Head() );

		// Go through all the fonts and try to find one that fits
		int nIndex = 0;
		GetTextImage()->ResizeImageToContentMaxWidth( GetWide() );
		while ( ( GetTextImage()->IsWrapping() || GetTextImage()->GetEllipsesPosition() ) && nIndex < m_vecFonts.Count() )
		{
			SetFont( m_vecFonts[ nIndex ] );
			GetTextImage()->ResizeImageToContentMaxWidth( GetWide() );

			++nIndex;
		}

		// Go through each character in the buffer and look for color change codes.
		// When a code is found, add a color change into the text image, where we 
		// use the color code as an index into the map.
		const wchar_t* pwszText = GetTextImage()->GetUText();
		int nTextIndex = 0;
		GetTextImage()->ClearColorChangeStream();
		while( pwszText && pwszText[0] )
		{
			auto idx = m_mapColors.Find( pwszText[0] );
			if ( idx != m_mapColors.InvalidIndex() )
			{
				GetTextImage()->AddColorChange( m_mapColors[ idx ], nTextIndex );
			}

			++nTextIndex;
			++pwszText;
		}
	}

private:

	CUtlVector< HFont > m_vecFonts;
	CUtlMap< int, Color > m_mapColors;
};

DECLARE_BUILD_FACTORY( CAutoFittingLabel );

class CGenericSwoop : public CControlPointIconSwoop
{
	DECLARE_CLASS_SIMPLE( CGenericSwoop, CControlPointIconSwoop );
	CGenericSwoop( float flSwoopTime, bool bDown )
		: CControlPointIconSwoop( NULL, "swoop", bDown )
	{
		vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/ClientScheme.res", "ClientScheme");
		SetScheme(scheme);
		SetProportional( true );

		SetZPos( 50000 );
		SetRotation( bDown ? ROTATED_UNROTATED : ROTATED_FLIPPED );
		GetMMDashboardParentManager()->AddPanel( this );
		PostMessage( this, new KeyValues( "StartSwoop" ), flSwoopTime );
	}

	virtual ~CGenericSwoop()
	{
		GetMMDashboardParentManager()->RemovePanel( this );
	}

	MESSAGE_FUNC( MsgStartSwoop, "StartSwoop" )
	{
		StartSwoop();
		PostMessage( this, new KeyValues( "Delete" ), STARTCAPANIM_SWOOP_LENGTH );
	}
};

void CreateSwoop( int nX, int nY, int nWide, int nTall, float flDelay, bool bDown )
{
	CGenericSwoop* pSwoop = new CGenericSwoop( flDelay, bDown );
	pSwoop->MakeReadyForUse();
	pSwoop->SetBounds( nX, nY, nWide, nTall );
}

#define MOD_CREDITS_FILE "cfg/solo/modcredits.txt"
#define MOD_OOBE_FILE "cfg/solo/oobe_config.txt"
#define TFSOLO_CUSTOM_MATCH_CONFIG_FILE "cfg/solo/custom_match_config.txt"
#define TFSOLO_CUSTOM_MATCH_CONFIG_MVM_FILE "cfg/solo/custom_match_config_mvm.txt"
#define TFSOLO_CUSTOM_MATCH_MAPS_FILE "cfg/solo/maps_config.txt"
#define TFSOLO_WORKSHOP_CACHE_FILE "workshop_localcache.txt"

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFModCreditsDialog::CTFModCreditsDialog(vgui::Panel* parent, bool bEmbed) : BaseClass(NULL, "TFModCreditsDialog")
{
	m_bEmbedded = bEmbed;

	// Need to use the clientscheme (we're not parented to a clientscheme'd panel)
	vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx(enginevgui->GetPanel(PANEL_CLIENTDLL), "resource/ClientScheme.res", "ClientScheme");
	SetScheme(scheme);
	SetProportional(true);

	m_pListPanel = new vgui::PanelListPanel(this, "PanelListPanel");

	m_pList = NULL;

	m_pToolTip = new CTFTextToolTip(this);
	m_pToolTipEmbeddedPanel = new vgui::EditablePanel(this, "TooltipPanel");
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled(false);
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled(false);
	m_pToolTip->SetEmbeddedPanel(m_pToolTipEmbeddedPanel);
	m_pToolTip->SetTooltipDelay(0);

	m_pDescription = new CInfoDescription();

	KeyValuesAD creditsKV( "credits" );
	if ( creditsKV->LoadFromFile( g_pFullFileSystem, MOD_CREDITS_FILE, "GAME" ) )
	{
		KeyValues* key = creditsKV->GetFirstSubKey();
		while ( key )
		{
			m_pDescription->InitFromFile( key->GetName() );
			key = key->GetNextKey();
		}
	}
	else
	{
		Msg("Unable to parse modcredits.txt into keyvalues.\n");
	}
	m_pDescription->TransferCurrentValues(NULL);

	// 	MoveToCenterOfScreen();
	// 	SetSizeable( false );
	// 	SetDeleteSelfOnClose( true );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFModCreditsDialog::~CTFModCreditsDialog()
{
	delete m_pDescription;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFModCreditsDialog::ApplySchemeSettings(vgui::IScheme* pScheme)
{
	BaseClass::ApplySchemeSettings(pScheme);

	if (m_bEmbedded)
	{
		LoadControlSettings("resource/ui/TFModCreditsDialog_Embedded.res");
	}
	else
	{
		LoadControlSettings("resource/ui/TFModCreditsDialog.res");
	}
	m_pListPanel->SetFirstColumnWidth(0);

	CreateControls();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFModCreditsDialog::ApplySettings(KeyValues* inResourceData)
{
	BaseClass::ApplySettings(inResourceData);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFModCreditsDialog::OnClose()
{
	BaseClass::OnClose();

	TFModalStack()->PopModal(this);
	MarkForDeletion();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *command - 
//-----------------------------------------------------------------------------
void CTFModCreditsDialog::OnCommand(const char* command)
{
	if (!stricmp(command, "Ok"))
	{
		OnClose();
		return;
	}
	else if (!stricmp(command, "Close"))
	{
		OnClose();
		return;
	}

	BaseClass::OnCommand(command);
}

void CTFModCreditsDialog::OnKeyCodeTyped(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (code == KEY_ESCAPE)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodeTyped(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFModCreditsDialog::OnKeyCodePressed(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (GetBaseButtonCode(code) == KEY_XBUTTON_B || GetBaseButtonCode(code) == STEAMCONTROLLER_B || GetBaseButtonCode(code) == STEAMCONTROLLER_START)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodePressed(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFModCreditsDialog::CreateControls()
{
	DestroyControls();

	// Go through desciption creating controls
	CScriptObject* pObj;

	pObj = m_pDescription->pObjList;

	mpcontrol_t* pCtrl;

	Button* pButton;
	Label* pBox;
	TextEntry* pEdit;
	ComboBox* pCombo;
	CCvarSlider* pSlider;
	CScriptListItem* pListItem;

	Panel* objParent = m_pListPanel;

	IScheme* pScheme = scheme()->GetIScheme(GetScheme());
	vgui::HFont hTextFont = pScheme->GetFont("HudFontSmallestBold", true);
	vgui::HFont hCreditFont = pScheme->GetFont("HudFontMediumSecondary", true);
	Color tanDark = pScheme->GetColor("TanDark", Color(255, 0, 0, 255));
	Color creditColor = Color(255, 255, 255, 255);

	while (pObj)
	{
		if (pObj->type == O_OBSOLETE)
		{
			pObj = pObj->pNext;
			continue;
		}

		pCtrl = new mpcontrol_t(objParent, "mpcontrol_t");
		pCtrl->type = pObj->type;

		// Force it to invalidate scheme now, so we can change color afterwards and have it persist
		pCtrl->InvalidateLayout(true, true);

		switch (pCtrl->type)
		{
		case O_BOOL:
			//pBox = new CheckButton(pCtrl, "DescCheckButton", pObj->prompt);
			//pBox->SetSelected(false);
			pBox = new Label(pCtrl, "CreditLabel", pObj->prompt);

			pCtrl->pControl = (Panel*)pBox;
			pBox->SetFont(hCreditFont);

			pBox->InvalidateLayout(true, true);

			pBox->SetFgColor(creditColor);
			//pBox->SetDefaultColor(creditColor, pBox->GetBgColor());
			//pBox->SetArmedColor(creditColor, pBox->GetBgColor());
			//pBox->SetDepressedColor(creditColor, pBox->GetBgColor());
			//pBox->SetSelectedColor(creditColor, pBox->GetBgColor());
			//pBox->SetHighlightColor(creditColor);
			break;
		case O_STRING:
		case O_NUMBER:
			pEdit = new TextEntry(pCtrl, "DescTextEntry");
			pEdit->InsertString(pObj->defValue);
			pCtrl->pControl = (Panel*)pEdit;
			pEdit->SetFont(hTextFont);

			pEdit->InvalidateLayout(true, true);
			pEdit->SetBgColor(Color(0, 0, 0, 255));
			break;
		case O_LIST:
		{
			pCombo = new ComboBox(pCtrl, "DescComboBox", 5, false);

			// track which row matches the current value
			int iRow = -1;
			int iCount = 0;
			pListItem = pObj->pListItems;
			while (pListItem)
			{
				if (iRow == -1 && !Q_stricmp(pListItem->szValue, pObj->curValue))
					iRow = iCount;

				pCombo->AddItem(pListItem->szItemText, NULL);
				pListItem = pListItem->pNext;
				++iCount;
			}


			pCombo->ActivateItemByRow(iRow);

			pCtrl->pControl = (Panel*)pCombo;
			pCombo->SetFont(hTextFont);
		}
		break;
		case O_SLIDER:
			pSlider = new CCvarSlider(pCtrl, "DescSlider", "Test", pObj->fMin, pObj->fMax, pObj->cvarname, false);
			pCtrl->pControl = (Panel*)pSlider;
			break;
		case O_BUTTON:
			pButton = new CExButton(pCtrl, "DescButton", pObj->prompt, this, pObj->defValue);
			pButton->SetFont(hTextFont);
			pCtrl->pControl = (Panel*)pButton;
			break;
		case O_CATEGORY:
			pCtrl->SetBorder(pScheme->GetBorder("OptionsCategoryBorder"));
			break;
		default:
			break;
		}

		if (pCtrl->type != O_BOOL && pCtrl->type != O_BUTTON)
		{
			pCtrl->pPrompt = new vgui::Label(pCtrl, "DescLabel", "");
			pCtrl->pPrompt->SetContentAlignment(vgui::Label::a_west);
			pCtrl->pPrompt->SetTextInset(5, 0);
			pCtrl->pPrompt->SetText(pObj->prompt);
			pCtrl->pPrompt->SetFont(hTextFont);

			pCtrl->pPrompt->InvalidateLayout(true, true);

			if (pCtrl->type == O_CATEGORY)
			{
				pCtrl->pPrompt->SetFont(pScheme->GetFont("HudFontSmallBold", true));
				pCtrl->pPrompt->SetFgColor(pScheme->GetColor("TanLight", Color(255, 0, 0, 255)));
			}
			else
			{
				pCtrl->pPrompt->SetFgColor(tanDark);
			}
		}

		pCtrl->pScrObj = pObj;

		switch (pCtrl->type)
		{
		case O_BOOL:
		case O_STRING:
		case O_NUMBER:
		case O_LIST:
		case O_BUTTON:
		case O_CATEGORY:
			pCtrl->SetSize(m_iControlW, m_iControlH);
			break;
		case O_SLIDER:
			pCtrl->SetSize(m_iSliderW, m_iSliderH);
			break;
		default:
			break;
		}

		// Hook up the tooltip, if the entry has one
		if (pObj->tooltip && pObj->tooltip[0])
		{
			if (pCtrl->pPrompt)
			{
				pCtrl->pPrompt->SetTooltip(m_pToolTip, pObj->tooltip);
			}
			else
			{
				pCtrl->SetTooltip(m_pToolTip, pObj->tooltip);
				pCtrl->pControl->SetTooltip(m_pToolTip, pObj->tooltip);
			}
		}

		m_pListPanel->AddItem(NULL, pCtrl);

		// Link it in
		if (!m_pList)
		{
			m_pList = pCtrl;
			pCtrl->next = NULL;
		}
		else
		{
			mpcontrol_t* p;
			p = m_pList;
			while (p)
			{
				if (!p->next)
				{
					p->next = pCtrl;
					pCtrl->next = NULL;
					break;
				}
				p = p->next;
			}
		}

		pObj = pObj->pNext;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFModCreditsDialog::DestroyControls()
{
	m_pList = NULL;
	m_pListPanel->DeleteAllItems();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFModCreditsDialog::Deploy(void)
{
	SetVisible(true);
	MakePopup();
	MoveToFront();
	SetKeyBoardInputEnabled(true);
	SetMouseInputEnabled(true);
	TFModalStack()->PushModal(this);

	// Center it, keeping requested size
	int x, y, ww, wt, wide, tall;
	vgui::surface()->GetWorkspaceBounds(x, y, ww, wt);
	GetSize(wide, tall);
	SetPos(x + ((ww - wide) / 2), y + ((wt - tall) / 2));
}


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFCustomMatchSettingsDialog::CTFCustomMatchSettingsDialog(vgui::Panel* parent, bool bIsMVM) : BaseClass(NULL, "TFCustomMatchSettingsDialog")
{
	// Need to use the clientscheme (we're not parented to a clientscheme'd panel)
	vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx(enginevgui->GetPanel(PANEL_CLIENTDLL), "resource/ClientScheme.res", "ClientScheme");
	SetScheme(scheme);
	SetProportional(true);

	m_pListPanel = new vgui::PanelListPanel(this, "PanelListPanel");

	m_pList = NULL;

	m_pToolTip = new CTFTextToolTip(this);
	m_pToolTipEmbeddedPanel = new vgui::EditablePanel(this, "TooltipPanel");
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled(false);
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled(false);
	m_pToolTip->SetEmbeddedPanel(m_pToolTipEmbeddedPanel);
	m_pToolTip->SetTooltipDelay(0);

	m_pDescription = new CInfoDescription();
	m_pDescription->setDescription("SERVER_OPTIONS");
	if (bIsMVM)
	{
		m_pDescription->InitFromFile(TFSOLO_CUSTOM_MATCH_CONFIG_MVM_FILE);
	}
	else
	{
		m_pDescription->InitFromFile(TFSOLO_CUSTOM_MATCH_CONFIG_FILE);
	}
	//m_pDescription->TransferCurrentValues( NULL );

	m_iszRequestedMap = "";
	m_iRequestedMode = 0;
	m_iszRequestedMapMod = NULL;
	m_iszRequestedMapOverride = NULL;
	m_iszRequestedMapMVMMission = NULL;

	// 	MoveToCenterOfScreen();
	// 	SetSizeable( false );
	// 	SetDeleteSelfOnClose( true );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFCustomMatchSettingsDialog::~CTFCustomMatchSettingsDialog()
{
	delete m_pDescription;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::ApplySchemeSettings(vgui::IScheme* pScheme)
{
	BaseClass::ApplySchemeSettings(pScheme);

	LoadControlSettings("resource/ui/TFCustomMatchSettingsDialog.res");
	m_pListPanel->SetFirstColumnWidth(0);

	CreateControls();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::ApplySettings(KeyValues* inResourceData)
{
	BaseClass::ApplySettings(inResourceData);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::OnClose()
{
	BaseClass::OnClose();

	TFModalStack()->PopModal(this);
	MarkForDeletion();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *command - 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::OnCommand(const char* command)
{
	if ( !stricmp(command, "Ok") )
	{
		StartMatch();
		OnClose();
		return;
	}
	else if (!stricmp(command, "Close"))
	{
		OnClose();
		if ( g_pTFCustomMatchModeDialog.Get() == NULL )
		{
			g_pTFCustomMatchModeDialog = vgui::SETUP_PANEL( new CTFCustomMatchModeDialog( NULL ) );
		}
		g_pTFCustomMatchModeDialog->m_iLastCategory = m_iLastCategory;
		g_pTFCustomMatchModeDialog->Deploy( m_iszRequestedMap );

		return;
	}

	BaseClass::OnCommand(command);
}

void CTFCustomMatchSettingsDialog::OnKeyCodeTyped(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (code == KEY_ESCAPE)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodeTyped(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::OnKeyCodePressed(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (GetBaseButtonCode(code) == KEY_XBUTTON_B || GetBaseButtonCode(code) == STEAMCONTROLLER_B || GetBaseButtonCode(code) == STEAMCONTROLLER_START)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodePressed(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::CreateControls()
{
	DestroyControls();

	if ( !m_iszRequestedMap )
	{
		return;
	}

	// Go through desciption creating controls
	CScriptObject* pObj;

	pObj = m_pDescription->pObjList;

	mpcontrol_t* pCtrl;

	Button* pButton;
	CheckButton* pBox;
	TextEntry* pEdit;
	ComboBox* pCombo;
	CCvarSlider* pSlider;
	CScriptListItem* pListItem;

	Panel* objParent = m_pListPanel;

	IScheme* pScheme = scheme()->GetIScheme(GetScheme());
	vgui::HFont hTextFont = pScheme->GetFont("HudFontSmallestBold", true);
	Color tanDark = pScheme->GetColor("TanDark", Color(255, 0, 0, 255));
	Color creditColor = Color(255, 255, 255, 255);

	while (pObj)
	{
		if (pObj->type == O_OBSOLETE)
		{
			pObj = pObj->pNext;
			continue;
		}

		pCtrl = new mpcontrol_t(objParent, "mpcontrol_t");
		pCtrl->type = pObj->type;

		// Force it to invalidate scheme now, so we can change color afterwards and have it persist
		pCtrl->InvalidateLayout(true, true);

		switch (pCtrl->type)
		{
		case O_BOOL:
			pBox = new CheckButton(pCtrl, "DescCheckButton", pObj->prompt);
			pBox->SetSelected(pObj->fdefValue != 0.0f ? true : false);

			pCtrl->pControl = (Panel*)pBox;
			pBox->SetFont(hTextFont);

			pBox->InvalidateLayout(true, true);

			pBox->SetFgColor(tanDark);
			pBox->SetDefaultColor(tanDark, pBox->GetBgColor());
			pBox->SetArmedColor(tanDark, pBox->GetBgColor());
			pBox->SetDepressedColor(tanDark, pBox->GetBgColor());
			pBox->SetSelectedColor(tanDark, pBox->GetBgColor());
			pBox->SetHighlightColor(tanDark);
			pBox->GetCheckImage()->SetColor(tanDark);
			break;
		case O_STRING:
			pEdit = new TextEntry(pCtrl, "DescTextEntry");
			pEdit->InsertString(pObj->defValue);
			pCtrl->pControl = (Panel*)pEdit;
			pEdit->SetFont(hTextFont);

			pEdit->InvalidateLayout(true, true);
			pEdit->SetBgColor(Color(0, 0, 0, 255));
			break;
		case O_NUMBER:
			pSlider = new CCvarSlider(pCtrl, "DescSlider", "Test", pObj->fMin, pObj->fMax, pObj->cvarname, false, true);
			pCtrl->pControl = (Panel*)pSlider;
			pSlider->SetSliderValue( pObj->fdefValue );
			break;
		case O_LIST:
		{
			pCombo = new ComboBox(pCtrl, "DescComboBox", 5, false);

			// track which row matches the current value
			int iRow = -1;
			int iCount = 0;
			pListItem = pObj->pListItems;
			while (pListItem)
			{
				if (iRow == -1 && !Q_stricmp(pListItem->szValue, pObj->curValue))
					iRow = iCount;

				pCombo->AddItem(pListItem->szItemText, NULL);
				pListItem = pListItem->pNext;
				++iCount;
			}


			pCombo->ActivateItemByRow(iRow);

			pCtrl->pControl = (Panel*)pCombo;
			pCombo->SetFont(hTextFont);
		}
		break;
		case O_SLIDER:
			pSlider = new CCvarSlider(pCtrl, "DescSlider", "Test", pObj->fMin, pObj->fMax, pObj->cvarname, false);
			pCtrl->pControl = (Panel*)pSlider;
			pSlider->SetSliderValue( pObj->fdefValue );
			break;
		case O_BUTTON:
			pButton = new CExButton(pCtrl, "DescButton", pObj->prompt, this, pObj->defValue);
			pButton->SetFont(hTextFont);
			pCtrl->pControl = (Panel*)pButton;
			break;
		case O_CATEGORY:
			pCtrl->SetBorder(pScheme->GetBorder("OptionsCategoryBorder"));
			break;
		default:
			break;
		}

		if (pCtrl->type != O_BOOL && pCtrl->type != O_BUTTON)
		{
			pCtrl->pPrompt = new vgui::Label(pCtrl, "DescLabel", "");
			pCtrl->pPrompt->SetContentAlignment(vgui::Label::a_west);
			pCtrl->pPrompt->SetTextInset(5, 0);
			pCtrl->pPrompt->SetText(pObj->prompt);
			pCtrl->pPrompt->SetFont(hTextFont);

			pCtrl->pPrompt->InvalidateLayout(true, true);

			if (pCtrl->type == O_CATEGORY)
			{
				pCtrl->pPrompt->SetFont(pScheme->GetFont("HudFontSmallBold", true));
				pCtrl->pPrompt->SetFgColor(pScheme->GetColor("TanLight", Color(255, 0, 0, 255)));
			}
			else
			{
				pCtrl->pPrompt->SetFgColor(tanDark);
			}
		}

		pCtrl->pScrObj = pObj;

		switch (pCtrl->type)
		{
		case O_BOOL:
		case O_STRING:
		case O_LIST:
		case O_BUTTON:
		case O_CATEGORY:
			pCtrl->SetSize(m_iControlW, m_iControlH);
			break;
		case O_NUMBER:
		case O_SLIDER:
			pCtrl->SetSize(m_iSliderW, m_iSliderH + 10);
			break;
		default:
			break;
		}

		// Hook up the tooltip, if the entry has one
		if (pObj->tooltip && pObj->tooltip[0])
		{
			if (pCtrl->pPrompt)
			{
				pCtrl->pPrompt->SetTooltip(m_pToolTip, pObj->tooltip);
			}
			else
			{
				pCtrl->SetTooltip(m_pToolTip, pObj->tooltip);
				pCtrl->pControl->SetTooltip(m_pToolTip, pObj->tooltip);
			}
		}

		m_pListPanel->AddItem(NULL, pCtrl);

		// Link it in
		if (!m_pList)
		{
			m_pList = pCtrl;
			pCtrl->next = NULL;
		}
		else
		{
			mpcontrol_t* p;
			p = m_pList;
			while (p)
			{
				if (!p->next)
				{
					p->next = pCtrl;
					pCtrl->next = NULL;
					break;
				}
				p = p->next;
			}
		}

		pObj = pObj->pNext;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::DestroyControls()
{
	mpcontrol_t* p, * n;

	p = m_pList;
	while (p)
	{
		n = p->next;
		//
		if (p->pControl)
		{
			p->pControl->MarkForDeletion();
			p->pControl = NULL;
		}
		if (p->pPrompt)
		{
			p->pPrompt->MarkForDeletion();
			p->pPrompt = NULL;
		}
		delete p;
		p = n;
	}

	m_pList = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::Deploy( const char* map, int mode, const char* mapmod, const char* mapoverride, const char* mvmmission )
{
	m_iszRequestedMap = V_strdup(map);
	m_iRequestedMode = mode;
	if ( mapmod && mapmod[0] )
	{
		m_iszRequestedMapMod = V_strdup( mapmod );
	}
	else
	{
		m_iszRequestedMapMod = NULL;
	}
	if ( mapoverride && mapoverride[0] )
	{
		m_iszRequestedMapOverride = V_strdup( mapoverride );
	}
	else
	{
		m_iszRequestedMapOverride = NULL;
	}
	if ( mvmmission && mvmmission[0] )
	{
		m_iszRequestedMapMVMMission = V_strdup( mvmmission );
	}
	else
	{
		m_iszRequestedMapMVMMission = NULL;
	}

	SetVisible(true);
	MakePopup();
	MoveToFront();
	SetKeyBoardInputEnabled(true);
	SetMouseInputEnabled(true);
	TFModalStack()->PushModal(this);

	// Center it, keeping requested size
	int x, y, ww, wt, wide, tall;
	vgui::surface()->GetWorkspaceBounds(x, y, ww, wt);
	GetSize(wide, tall);
	SetPos(x + ((ww - wide) / 2), y + ((wt - tall) / 2));
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::GatherCurrentValues()
{
	if ( !m_pDescription )
		return;

	// OK
	CheckButton* pBox;
	TextEntry* pEdit;
	ComboBox* pCombo;
	CCvarSlider* pSlider;

	mpcontrol_t* pList;

	CScriptObject* pObj;
	CScriptListItem* pItem;

	char szValue[256];
	char strValue[256];

	pList = m_pList;
	while (pList)
	{
		pObj = pList->pScrObj;

		if (pObj->type == O_CATEGORY || pObj->type == O_BUTTON)
		{
			pList = pList->next;
			continue;
		}

		if (!pList->pControl)
		{
			pObj->SetCurValue(pObj->defValue);
			pList = pList->next;
			continue;
		}

		switch (pObj->type)
		{
		case O_BOOL:
			pBox = (CheckButton*)pList->pControl;
			sprintf(szValue, "%s", pBox->IsSelected() ? "1" : "0");
			break;
		case O_NUMBER:
			pSlider = (CCvarSlider*)pList->pControl;
			sprintf(szValue, "%.2f", pSlider->GetSliderValue());
			break;
		case O_STRING:
			pEdit = (TextEntry*)pList->pControl;
			pEdit->GetText(strValue, sizeof(strValue));
			sprintf(szValue, "%s", strValue);
			break;
		case O_LIST:
		{
			pCombo = (ComboBox*)pList->pControl;
			// pCombo->GetText( strValue, sizeof( strValue ) );
			int activeItem = pCombo->GetActiveItem();

			pItem = pObj->pListItems;
			//			int n = (int)pObj->fdefValue;

			while (pItem)
			{
				if (!activeItem--)
					break;

				pItem = pItem->pNext;
			}

			if (pItem)
			{
				sprintf(szValue, "%s", pItem->szValue);
			}
			else  // Couln't find index
			{
				//assert(!("Couldn't find string in list, using default value"));
				sprintf(szValue, "%s", pObj->defValue);
			}
			break;
		}
		case O_SLIDER:
			pSlider = (CCvarSlider*)pList->pControl;
			sprintf(szValue, "%.2f", pSlider->GetSliderValue());
			break;
		}

		// Remove double quotes and % characters
		UTIL_StripInvalidCharacters(szValue, sizeof(szValue));

		V_strcpy_safe(strValue, szValue);

		pObj->SetCurValue(strValue);

		pList = pList->next;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchSettingsDialog::StartMatch(void)
{
	engine->ClientCmd_Unrestricted( "disconnect\n" );

	// reset server enforced cvars
	g_pCVar->RevertFlaggedConVars( FCVAR_REPLICATED );
	g_pCVar->RevertFlaggedConVars( FCVAR_CHEAT );

	// Get the values from the controls:
	GatherCurrentValues();

	// Apply the cvars
	if ( m_pDescription )
	{
		m_pDescription->WriteToConfig();
	}

	bool bIsUnsupported = false;

	KeyValuesAD config( "maps_config" );
	if ( !config->LoadFromFile( g_pFullFileSystem, TFSOLO_CUSTOM_MATCH_MAPS_FILE, "GAME" ) )
	{
		Msg("Unable to parse maps_config.txt into keyvalues.\n");
		return;
	}
	KeyValues* maps = config->FindKey( "maps" );
	if ( !maps )
	{
		return;
	}
	KeyValues* mapKV = maps->FindKey( m_iszRequestedMap );
	if ( !mapKV )
	{
		bIsUnsupported = true;
	}

	if ( !bIsUnsupported )
	{
		KeyValues* save = TFInventoryManager()->GetSaveData();
		KeyValues* saveMaps = NULL;
		KeyValues* saveMap = NULL;
		if ( save )
		{
			saveMaps = save->FindKey( "Maps" );
			if ( !saveMaps )
			{
				saveMaps = save->CreateKey( "Maps" );
			}
			saveMap = saveMaps->FindKey( m_iszRequestedMap );
			if ( !saveMap )
			{
				saveMap = saveMaps->CreateKey( m_iszRequestedMap );
			}
			int saveVisits = saveMap->GetInt( "Visits" );
			saveVisits++;
			saveMap->SetInt( "Visits", saveVisits );
			TFInventoryManager()->WriteSaveData();
		}
	
		const char* loadArt = mapKV->GetString( "loadArt" );
		if ( loadArt && loadArt[0] )
		{
			ConVarRef cl_loadingimage_override( "cl_loadingimage_override" );
			cl_loadingimage_override.SetValue( loadArt );
			ConVarRef cl_loadingimage_map( "cl_loadingimage_map" );
			cl_loadingimage_map.SetValue( 1 );
		}

		ConVarRef tfsolo_mapentry( "tfsolo_mapentry" );
		tfsolo_mapentry.SetValue( m_iszRequestedMap );
	}

	char* mapFile = V_strdup( m_iszRequestedMap );
	if ( !V_strnicmp( mapFile, "workshop_", 9 ) )
	{
		mapFile[8] = '/';
	}

	ConVarRef tfsolo_quickplay_nav_unsupported( "tfsolo_quickplay_nav_unsupported" );
	if ( bIsUnsupported && tfsolo_quickplay_nav_unsupported.GetBool() )
	{
		engine->ClientCmd_Unrestricted( "nav_generate_auto 1\n" );
	}
	else
	{
		engine->ClientCmd_Unrestricted( "nav_generate_auto 0\n" );
	}

	if ( m_iRequestedMode == 1 )
	{
		engine->ClientCmd_Unrestricted( "sv_script_block_mapspawn 1\n" );
		engine->ClientCmd_Unrestricted( "sv_script_block_runscriptfile 1\n" );
		engine->ClientCmd_Unrestricted( "sv_script_block_entityscript 1\n" );
		engine->ClientCmd_Unrestricted( "mp_enableroundwaittime 0.04\n" );
		engine->ClientCmd_Unrestricted( "tf_roundstarttalk_disable 1\n" );
	}
	CFmtStr1024 fmtModeCommand(
		"tf_gamemode_override %u\n", m_iRequestedMode
	);
	engine->ClientCmd_Unrestricted( fmtModeCommand.Access() );
	if ( m_iszRequestedMapMod && m_iszRequestedMapMod[0] )
	{
		CFmtStr1024 fmtMapModCommand(
			"sv_mapentities_mod %s\n", m_iszRequestedMapMod
		);
		engine->ClientCmd_Unrestricted( fmtMapModCommand.Access() );
	}
	if ( m_iszRequestedMapOverride && m_iszRequestedMapOverride[0] )
	{
		CFmtStr1024 fmtMapModCommand(
			"sv_mapentities_override %s\n", m_iszRequestedMapOverride
		);
		engine->ClientCmd_Unrestricted( fmtMapModCommand.Access() );
	}
	if ( m_iszRequestedMapMVMMission && m_iszRequestedMapMVMMission[0] )
	{
		engine->ClientCmd_Unrestricted( "tf_mvm_disconnect_on_victory 1\n" );
		CFmtStr1024 fmtMapMissionCommand(
			"tf_mvm_popfile_mission %s\n", m_iszRequestedMapMVMMission 
		);
		engine->ClientCmd_Unrestricted( fmtMapMissionCommand.Access() );

		const char* mvmpopfile = "default";

		KeyValues* missions = NULL;
		if ( mapKV )
		{
			missions = mapKV->FindKey( "mvm" );
		}
		if ( missions )
		{
			KeyValues* missionkey = missions->FindKey( m_iszRequestedMapMVMMission );
			if ( missionkey )
			{
				mvmpopfile = V_strdup( missionkey->GetString( "file" ) );
			}
		}
		CFmtStr1024 fmtMapModCommand(
			"tf_mvm_popfile_requested %s\n", mvmpopfile
		);
		engine->ClientCmd_Unrestricted( fmtMapModCommand.Access() );
	}

	CFmtStr1024 fmtMapCommand(
		"wait\nwait\nmaxplayers 33\n\nprogress_enable\nmap %s\n", mapFile
	);
	engine->ClientCmd_Unrestricted( fmtMapCommand.Access() );
	//GetMMDashboard()->OnCommand("dimmer_hide");
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFCustomMatchMVMMissionDialog::CTFCustomMatchMVMMissionDialog(vgui::Panel* parent) : BaseClass(NULL, "TFCustomMatchMVMMissionDialog")
{
	// Need to use the clientscheme (we're not parented to a clientscheme'd panel)
	vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx(enginevgui->GetPanel(PANEL_CLIENTDLL), "resource/ClientScheme.res", "ClientScheme");
	SetScheme(scheme);
	SetProportional(true);

	m_pListPanel = new vgui::PanelListPanel(this, "PanelListPanel");

	m_TitleLabel = new CExLabel(this, "TitleLabel", "");
	m_DescLabel = new CExLabel(this, "DescLabel", "");

	m_pToolTip = new CTFTextToolTip(this);
	m_pToolTipEmbeddedPanel = new vgui::EditablePanel(this, "TooltipPanel");
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled(false);
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled(false);
	m_pToolTip->SetEmbeddedPanel(m_pToolTipEmbeddedPanel);
	m_pToolTip->SetTooltipDelay(0);

	m_iszRequestedMap = "";
	m_iRequestedMode = 0;
	m_iLastCategory = 0;
	m_iszRequestedMapMod = NULL;
	m_iszRequestedMapOverride = NULL;

	MissionDesc.SetLessFunc( DefLessFunc( const char* ) );
	MissionDesc.Purge();

	// 	MoveToCenterOfScreen();
	// 	SetSizeable( false );
	// 	SetDeleteSelfOnClose( true );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFCustomMatchMVMMissionDialog::~CTFCustomMatchMVMMissionDialog()
{
	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMVMMissionDialog::ApplySchemeSettings(vgui::IScheme* pScheme)
{
	BaseClass::ApplySchemeSettings(pScheme);

	LoadControlSettings("resource/ui/TFCustomMatchMVMMissionDialog.res");
	m_pListPanel->SetFirstColumnWidth(0);
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMVMMissionDialog::ApplySettings(KeyValues* inResourceData)
{
	BaseClass::ApplySettings(inResourceData);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMVMMissionDialog::OnClose()
{
	BaseClass::OnClose();

	TFModalStack()->PopModal(this);
	MarkForDeletion();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *command - 
//-----------------------------------------------------------------------------
void CTFCustomMatchMVMMissionDialog::OnCommand(const char* command)
{
	if ( !stricmp( command, "Ok" ))
	{
		OnClose();
		return;
	}
	else if ( !stricmp( command, "Close" ) )
	{
		OnClose();
		if ( g_pTFCustomMatchModeDialog.Get() == NULL )
		{
			g_pTFCustomMatchModeDialog = vgui::SETUP_PANEL( new CTFCustomMatchModeDialog( NULL ) );
		}
		g_pTFCustomMatchModeDialog->m_iLastCategory = m_iLastCategory;
		g_pTFCustomMatchModeDialog->Deploy( m_iszRequestedMap );

		return;
	}
	else if ( !V_strnicmp( command, "mvm$", 4 ) )
	{
		CUtlStringList outStr;
		V_SplitString( command, "$", outStr );
		const char* mvmmissionname = V_strdup( outStr[1] );

		if ( g_pTFCustomMatchSettingsDialog.Get() == NULL )
		{
			g_pTFCustomMatchSettingsDialog = vgui::SETUP_PANEL( new CTFCustomMatchSettingsDialog( NULL, true ) );
		}
		g_pTFCustomMatchSettingsDialog->m_iLastCategory = m_iLastCategory;
		g_pTFCustomMatchSettingsDialog->Deploy( m_iszRequestedMap, m_iRequestedMode, m_iszRequestedMapMod, m_iszRequestedMapOverride, mvmmissionname );

		OnClose();
		return;
	}

	BaseClass::OnCommand( command );
}

void CTFCustomMatchMVMMissionDialog::OnKeyCodeTyped(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (code == KEY_ESCAPE)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodeTyped(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMVMMissionDialog::OnKeyCodePressed(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (GetBaseButtonCode(code) == KEY_XBUTTON_B || GetBaseButtonCode(code) == STEAMCONTROLLER_B || GetBaseButtonCode(code) == STEAMCONTROLLER_START)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodePressed(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMVMMissionDialog::CreateControls()
{
	DestroyControls();

	if ( !m_iszRequestedMap )
	{
		return;
	}

	Panel* objParent = m_pListPanel;
	m_pListPanel->SetNumColumns( 1 );

	IScheme* pScheme = scheme()->GetIScheme(GetScheme());
	vgui::HFont hTextFont = pScheme->GetFont("HudFontSmallestBold", true);
	Color tanDark = pScheme->GetColor("TanDark", Color(255, 0, 0, 255));
	Color textColor = Color(255, 255, 255, 255);
	Color textShadowColor = Color(0, 0, 0, 255);
	Color textGreenColor = Color(0, 255, 0, 255);
	Color textYellowColor = Color(255, 255, 0, 255);

	KeyValuesAD config("maps_config");
	if ( !config->LoadFromFile( g_pFullFileSystem, TFSOLO_CUSTOM_MATCH_MAPS_FILE, "GAME" ) )
	{
		Msg("Unable to parse maps_config.txt into keyvalues.\n");
		return;
	}
	KeyValues* maps = config->FindKey("maps");
	if ( !maps )
	{
		return;
	}
	KeyValues* map = maps->FindKey( m_iszRequestedMap );
	KeyValues* missions = NULL;
	if ( map )
	{
		missions = map->FindKey( "mvm" );
	}
	if ( !map || !missions )
	{
		// TODO: generic missions list

		EditablePanel* holder = new EditablePanel(objParent, "MissionHolder");
		//holder->SetSize(1024, 64);
		holder->SetAutoResize( PIN_TOPLEFT, Panel::AUTORESIZE_RIGHT, 0, 0, 0, 0 );

		wchar_t wszText[1024] = L"Default Mission";
		CFmtStr1024 fmtModeCommand(
			"mvm$%s", "default"
		);
		CExButton* mapButton = new CExButton(holder, "ModeButton", wszText, this, fmtModeCommand);
		//mapButton->SetSize(1024, 64);
		mapButton->SetAutoResize( PIN_TOPLEFT, Panel::AUTORESIZE_RIGHT, 0, 0, 0, 0 );
		mapButton->SetZPos(3);
		mapButton->AddActionSignalTarget(this);
		mapButton->SetVisible(true);
		mapButton->PassMouseTicksTo(this, true);
		mapButton->SetFont(pScheme->GetFont("HudFontSmallBold", true));
		MissionDesc.InsertOrReplace(V_strdup(fmtModeCommand), "");

		m_pListPanel->AddItem(NULL, holder);

		return;
	}
	KeyValues* save = TFInventoryManager()->GetSaveData();
	KeyValues* saveMaps = NULL;
	KeyValues* saveMap = NULL;
	KeyValues* saveMapMVMMissions = NULL;
	bool bHasMapSave = false;
	if ( save )
	{
		saveMaps = save->FindKey( "Maps" );
		if ( saveMaps )
		{
			saveMap = saveMaps->FindKey( m_iszRequestedMap );
			if ( saveMap )
			{
				saveMapMVMMissions = saveMap->FindKey( "mvm" );
				if ( saveMapMVMMissions )
				{
					bHasMapSave = true;
				}
			}
		}
	}

	CUtlVector<MissionOption> possibleMissions;

	KeyValues* key = missions->GetFirstSubKey();
	while ( key )
	{
		MissionOption option;
		
		option.File = V_strdup( key->GetString( "file" ) );
		option.Name = V_strdup( key->GetString( "name" ) );
		option.Type = V_strdup( key->GetString( "type", "#TF_MVM_Challenge_Invasion" ) );
		option.Skill = V_strdup( key->GetString( "skill", "#TF_MvM_Normal" ) );
		option.Tour = V_strdup( key->GetString( "tour", "N/A" ) );
		option.MissionName = V_strdup( key->GetName() );
		option.BestRank = "-";
		if ( bHasMapSave )
		{
			KeyValues* saveMission = saveMapMVMMissions->FindKey( key->GetName() );
			if ( saveMission && saveMission->FindKey("BestRank") )
			{
				float fPercent = saveMission->GetFloat("BestRank");
				const char* pletterScore = "F";
				if ( fPercent >= 1.0 )
				{
					pletterScore = "A+";
				}
				else if ( fPercent >= 0.9 )
				{
					pletterScore = "A";
				}
				else if ( fPercent >= 0.8 )
				{
					pletterScore = "B";
				}
				else if ( fPercent >= 0.7 )
				{
					pletterScore = "C";
				}
				else if ( fPercent >= 0.6 )
				{
					pletterScore = "D";
				}
				option.BestRank = V_strdup( pletterScore );
			}
		}
		option.WaveCount = key->GetInt( "waves" );

		possibleMissions.AddToTail( option );

		key = key->GetNextKey();
	}

	bool bFirstItem = false;

	FOR_EACH_VEC( possibleMissions, a )
	{
		MissionOption mode = possibleMissions[a];

		EditablePanel* holder = new EditablePanel(objParent, "MissionHolder");
		//holder->SetSize(1024, 64);
		holder->SetAutoResize( PIN_TOPLEFT, Panel::AUTORESIZE_RIGHT, 0, 0, 0, 0 );

		CFmtStr1024 fmtModeDesc(
			"%s_Desc", mode.Tour
		);
		wchar_t wszText[1024] = L"";
		wchar_t wszNumber1[16] = L"";
		wchar_t wszFmt[64] = L"%s1 (%s2) | %s3 | Tour: %s4 | Waves: %s5 | Best Rating: %s6";
		V_swprintf_safe(wszNumber1, L"%i", mode.WaveCount);
		wchar_t wszRank[ 8 ];
		g_pVGuiLocalize->ConvertANSIToUnicode( mode.BestRank, wszRank, sizeof( wszRank ) );
		wchar_t wszMissionName[1024] = L"";
		wchar_t wszMissionType[1024] = L"";
		wchar_t wszMissionSkill[1024] = L"";
		wchar_t wszMissionTour[1024] = L"";
		if ( g_pVGuiLocalize->FindIndex( mode.Name ) != INVALID_LOCALIZE_STRING_INDEX )
		{
			V_swprintf_safe( wszMissionName, L"%ls", g_pVGuiLocalize->Find( mode.Name ) );
		}
		else 
		{
			g_pVGuiLocalize->ConvertANSIToUnicode( mode.Name, wszMissionName, sizeof( wszMissionName ) );
		}
		if ( g_pVGuiLocalize->FindIndex( mode.Type ) != INVALID_LOCALIZE_STRING_INDEX )
		{
			V_swprintf_safe( wszMissionType, L"%ls", g_pVGuiLocalize->Find( mode.Type ) );
		}
		else 
		{
			g_pVGuiLocalize->ConvertANSIToUnicode( mode.Type, wszMissionType, sizeof( wszMissionType ) );
		}
		if ( g_pVGuiLocalize->FindIndex( mode.Skill ) != INVALID_LOCALIZE_STRING_INDEX )
		{
			V_swprintf_safe( wszMissionSkill, L"%ls", g_pVGuiLocalize->Find( mode.Skill ) );
		}
		else 
		{
			g_pVGuiLocalize->ConvertANSIToUnicode( mode.Skill, wszMissionSkill, sizeof( wszMissionSkill ) );
		}
		if ( g_pVGuiLocalize->FindIndex( mode.Tour ) != INVALID_LOCALIZE_STRING_INDEX )
		{
			V_swprintf_safe( wszMissionTour, L"%ls", g_pVGuiLocalize->Find( mode.Tour ) );
		}
		else 
		{
			g_pVGuiLocalize->ConvertANSIToUnicode( mode.Tour, wszMissionTour, sizeof( wszMissionTour ) );
		}
		g_pVGuiLocalize->ConstructString_safe( wszText, wszFmt, 6, 
			wszMissionName,
			wszMissionType,
			wszMissionSkill,
			wszMissionTour, 
			wszNumber1,
			wszRank );
		CFmtStr1024 fmtModeCommand(
			"mvm$%s", mode.MissionName
		);
		CExButton* mapButton = new CExButton(holder, "ModeButton", wszText, this, fmtModeCommand);
		//mapButton->SetSize(1024, 64);
		mapButton->SetAutoResize( PIN_TOPLEFT, Panel::AUTORESIZE_RIGHT, 0, 0, 0, 0 );
		mapButton->SetZPos(3);
		mapButton->AddActionSignalTarget(this);
		mapButton->SetVisible(true);
		mapButton->PassMouseTicksTo(this, true);
		mapButton->SetFont(pScheme->GetFont("HudFontSmallBold", true));
		if (!bFirstItem)
		{
			mapButton->SetArmed(true);
			mapButton->RequestFocus(0);
			bFirstItem = true;
		}
		MissionDesc.InsertOrReplace(V_strdup(fmtModeCommand), V_strdup(fmtModeDesc));

		m_pListPanel->AddItem(NULL, holder);
	}
	
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMVMMissionDialog::OnCursorEnteredButton( KeyValues* data )
{
	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMVMMissionDialog::DestroyControls()
{
	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMVMMissionDialog::Deploy( const char* map, int mode, const char* mapmod, const char* mapoverride )
{
	m_iszRequestedMap = V_strdup(map);
	m_iRequestedMode = mode;
	if ( mapmod && mapmod[0] )
	{
		m_iszRequestedMapMod = V_strdup( mapmod );
	}
	else
	{
		m_iszRequestedMapMod = NULL;
	}
	if ( mapoverride && mapoverride[0] )
	{
		m_iszRequestedMapOverride = V_strdup( mapoverride );
	}
	else
	{
		m_iszRequestedMapOverride = NULL;
	}

	CreateControls();

	SetVisible(true);
	MakePopup();
	MoveToFront();
	SetKeyBoardInputEnabled(true);
	SetMouseInputEnabled(true);
	TFModalStack()->PushModal(this);

	// Center it, keeping requested size
	int x, y, ww, wt, wide, tall;
	vgui::surface()->GetWorkspaceBounds(x, y, ww, wt);
	GetSize(wide, tall);
	SetPos(x + ((ww - wide) / 2), y + ((wt - tall) / 2));
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFCustomMatchModeDialog::CTFCustomMatchModeDialog(vgui::Panel* parent) : BaseClass(NULL, "TFCustomMatchModeDialog")
{
	// Need to use the clientscheme (we're not parented to a clientscheme'd panel)
	vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx(enginevgui->GetPanel(PANEL_CLIENTDLL), "resource/ClientScheme.res", "ClientScheme");
	SetScheme(scheme);
	SetProportional(true);

	m_pListPanel = new vgui::PanelListPanel(this, "PanelListPanel");
	m_FavButton = new CExButton(this, "FavButton", "", this, "Fav");

	m_TitleLabel = new CExLabel(this, "TitleLabel", "");
	m_DescLabel = new CExLabel(this, "DescLabel", "");

	m_pToolTip = new CTFTextToolTip(this);
	m_pToolTipEmbeddedPanel = new vgui::EditablePanel(this, "TooltipPanel");
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled(false);
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled(false);
	m_pToolTip->SetEmbeddedPanel(m_pToolTipEmbeddedPanel);
	m_pToolTip->SetTooltipDelay(0);

	m_iszRequestedMap = "";
	m_iRequestedMode = 0;
	m_iLastCategory = 0;
	m_iszRequestedMapMod = NULL;
	m_iszRequestedMapOverride = NULL;

	MapDesc.SetLessFunc( DefLessFunc( const char* ) );
	MapDesc.Purge();

	// 	MoveToCenterOfScreen();
	// 	SetSizeable( false );
	// 	SetDeleteSelfOnClose( true );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFCustomMatchModeDialog::~CTFCustomMatchModeDialog()
{
	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchModeDialog::ApplySchemeSettings(vgui::IScheme* pScheme)
{
	BaseClass::ApplySchemeSettings(pScheme);

	LoadControlSettings("resource/ui/TFCustomMatchModeDialog.res");
	m_pListPanel->SetFirstColumnWidth(0);
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchModeDialog::ApplySettings(KeyValues* inResourceData)
{
	BaseClass::ApplySettings(inResourceData);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchModeDialog::OnClose()
{
	BaseClass::OnClose();

	TFModalStack()->PopModal(this);
	MarkForDeletion();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *command - 
//-----------------------------------------------------------------------------
void CTFCustomMatchModeDialog::OnCommand(const char* command)
{
	if ( !stricmp( command, "Ok" ))
	{
		OnClose();
		return;
	}
	else if ( !stricmp( command, "Close" ) )
	{
		OnClose();
		if ( g_pTFCustomMatchMapDialog.Get() == NULL )
		{
			g_pTFCustomMatchMapDialog = vgui::SETUP_PANEL( new CTFCustomMatchMapDialog( NULL ) );
		}
		g_pTFCustomMatchMapDialog->m_iSelectedCategory = m_iLastCategory;
		g_pTFCustomMatchMapDialog->m_pCategoryList->ActivateItemByRow(m_iLastCategory);
		g_pTFCustomMatchMapDialog->Deploy();

		return;
	}
	else if ( !stricmp( command, "Fav" ) )
	{
		KeyValues* save = TFInventoryManager()->GetSaveData();
		KeyValues* saveMaps = NULL;
		KeyValues* saveMap = NULL;
		if ( save )
		{
			saveMaps = save->FindKey( "Maps" );
			if ( !saveMaps )
			{
				saveMaps = save->CreateKey( "Maps" );
			}
			saveMap = saveMaps->FindKey( m_iszRequestedMap );
			if ( !saveMap )
			{
				saveMap = saveMaps->CreateKey( m_iszRequestedMap );
			}
		}
		else 
		{
			return;
		}

		if ( saveMap->GetInt("Fav") == 0 )
		{
			saveMap->SetInt("Fav", 1);
			m_FavButton->SetText("#TFSOLO_CustomMatch_RemoveFav");
		}
		else 
		{
			saveMap->SetInt("Fav", 0);
			m_FavButton->SetText("#TFSOLO_CustomMatch_AddToFav");
		}
		
		TFInventoryManager()->WriteSaveData();
		return;
	}
	else if ( !V_strnicmp( command, "map$", 4 ) )
	{
		CUtlStringList outStr;
		V_SplitString( command, "$", outStr );
		m_iszRequestedMap = V_strdup( outStr[1] );
		m_iRequestedMode = 0;

		bool bIsMVM = false;
		if ( V_strstr( m_iszRequestedMap, "mvm_" ) )
		{
			bIsMVM = true;
		}

		if ( bIsMVM )
		{
			if ( g_pTFCustomMatchMVMMissionDialog.Get() == NULL )
			{
				g_pTFCustomMatchMVMMissionDialog = vgui::SETUP_PANEL( new CTFCustomMatchMVMMissionDialog( NULL ) );
			}
			g_pTFCustomMatchMVMMissionDialog->m_iLastCategory = m_iLastCategory;
			g_pTFCustomMatchMVMMissionDialog->Deploy( m_iszRequestedMap, m_iRequestedMode, m_iszRequestedMapMod, m_iszRequestedMapOverride );
		}
		else 
		{
			if ( g_pTFCustomMatchSettingsDialog.Get() == NULL )
			{
				g_pTFCustomMatchSettingsDialog = vgui::SETUP_PANEL( new CTFCustomMatchSettingsDialog( NULL, bIsMVM ) );
			}
			g_pTFCustomMatchSettingsDialog->m_iLastCategory = m_iLastCategory;
			g_pTFCustomMatchSettingsDialog->Deploy( m_iszRequestedMap, m_iRequestedMode, m_iszRequestedMapMod, m_iszRequestedMapOverride, NULL );
		}

		OnClose();
		return;
	}
	else if ( !V_strnicmp( command, "mvm$", 4 ) )
	{
		CUtlStringList outStr;
		V_SplitString( command, "$", outStr );
		m_iRequestedMode = 0;

		if ( g_pTFCustomMatchMVMMissionDialog.Get() == NULL )
		{
			g_pTFCustomMatchMVMMissionDialog = vgui::SETUP_PANEL( new CTFCustomMatchMVMMissionDialog( NULL ) );
		}
		g_pTFCustomMatchMVMMissionDialog->m_iLastCategory = m_iLastCategory;
		g_pTFCustomMatchMVMMissionDialog->Deploy( m_iszRequestedMap, m_iRequestedMode, m_iszRequestedMapMod, m_iszRequestedMapOverride );

		OnClose();
		return;
	}
	else if ( !V_strnicmp( command, "mode$", 5 ) )
	{
		CUtlStringList outStr;
		V_SplitString( command, "$", outStr );
		m_iRequestedMode = V_atoi( outStr[1] );

		bool bIsMVM = false;
		if ( m_iRequestedMode == 0 && V_strstr( m_iszRequestedMap, "mvm_" ) )
		{
			bIsMVM = true;
		}

		if ( bIsMVM )
		{
			if ( g_pTFCustomMatchMVMMissionDialog.Get() == NULL )
			{
				g_pTFCustomMatchMVMMissionDialog = vgui::SETUP_PANEL( new CTFCustomMatchMVMMissionDialog( NULL ) );
			}
			g_pTFCustomMatchMVMMissionDialog->m_iLastCategory = m_iLastCategory;
			g_pTFCustomMatchMVMMissionDialog->Deploy( m_iszRequestedMap, m_iRequestedMode, m_iszRequestedMapMod, m_iszRequestedMapOverride );
		}
		else 
		{
			if ( g_pTFCustomMatchSettingsDialog.Get() == NULL )
			{
				g_pTFCustomMatchSettingsDialog = vgui::SETUP_PANEL( new CTFCustomMatchSettingsDialog( NULL, bIsMVM ) );
			}
			g_pTFCustomMatchSettingsDialog->m_iLastCategory = m_iLastCategory;
			g_pTFCustomMatchSettingsDialog->Deploy( m_iszRequestedMap, m_iRequestedMode, m_iszRequestedMapMod, m_iszRequestedMapOverride, NULL );
		}

		OnClose();
		return;
	}
	else if ( !V_strnicmp( command, "mod$", 4 ) )
	{
		CUtlStringList outStr;
		V_SplitString( command, "$", outStr );
		int modID = V_atoi( outStr[1] );
		auto mod = MapMods[modID];
		m_iRequestedMode = mod.ModeOverride;
		m_iszRequestedMap = V_strdup( mod.MapAlt );
		if ( mod.MapMod && mod.MapMod[0] )
		{
			m_iszRequestedMapMod = V_strdup( mod.MapMod );
		}
		if ( mod.MapOverride && mod.MapOverride[0] )
		{
			m_iszRequestedMapOverride = V_strdup( mod.MapOverride );
		}

		bool bIsMVM = false; // TODO: handle gamemode override with mvm gamemode

		if ( bIsMVM )
		{
			if ( g_pTFCustomMatchMVMMissionDialog.Get() == NULL )
			{
				g_pTFCustomMatchMVMMissionDialog = vgui::SETUP_PANEL( new CTFCustomMatchMVMMissionDialog( NULL ) );
			}
			g_pTFCustomMatchMVMMissionDialog->m_iLastCategory = m_iLastCategory;
			g_pTFCustomMatchMVMMissionDialog->Deploy( m_iszRequestedMap, m_iRequestedMode, m_iszRequestedMapMod, m_iszRequestedMapOverride );
		}
		else 
		{
			if ( g_pTFCustomMatchSettingsDialog.Get() == NULL )
			{
				g_pTFCustomMatchSettingsDialog = vgui::SETUP_PANEL( new CTFCustomMatchSettingsDialog( NULL, false ) );
			}
			g_pTFCustomMatchSettingsDialog->m_iLastCategory = m_iLastCategory;
			g_pTFCustomMatchSettingsDialog->Deploy( m_iszRequestedMap, m_iRequestedMode, m_iszRequestedMapMod, m_iszRequestedMapOverride, NULL );
		}

		OnClose();
		return;
	}

	BaseClass::OnCommand( command );
}

void CTFCustomMatchModeDialog::OnKeyCodeTyped(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (code == KEY_ESCAPE)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodeTyped(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchModeDialog::OnKeyCodePressed(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (GetBaseButtonCode(code) == KEY_XBUTTON_B || GetBaseButtonCode(code) == STEAMCONTROLLER_B || GetBaseButtonCode(code) == STEAMCONTROLLER_START)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodePressed(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchModeDialog::CreateControls()
{
	DestroyControls();

	if ( !m_iszRequestedMap )
	{
		return;
	}

	Panel* objParent = m_pListPanel;
	int column = (ScreenWidth() - 40) / 256;
	m_pListPanel->SetNumColumns( column );

	IScheme* pScheme = scheme()->GetIScheme(GetScheme());
	vgui::HFont hTextFont = pScheme->GetFont("HudFontSmallestBold", true);
	Color tanDark = pScheme->GetColor("TanDark", Color(255, 0, 0, 255));
	Color textColor = Color(255, 255, 255, 255);
	Color textShadowColor = Color(0, 0, 0, 255);
	Color textGreenColor = Color(0, 255, 0, 255);
	Color textYellowColor = Color(255, 255, 0, 255);

	KeyValuesAD config("maps_config");
	if ( !config->LoadFromFile( g_pFullFileSystem, TFSOLO_CUSTOM_MATCH_MAPS_FILE, "GAME" ) )
	{
		Msg("Unable to parse maps_config.txt into keyvalues.\n");
		return;
	}
	KeyValues* maps = config->FindKey("maps");
	if (!maps)
	{
		return;
	}
	KeyValues* map = maps->FindKey( m_iszRequestedMap );
	if (!map)
	{
		EditablePanel* holder = new EditablePanel(objParent, "ModeHolder");
		holder->SetSize(256, 256);

		ImagePanel* mapIcon = new ImagePanel(holder, "MapImage");
		mapIcon->SetSize(256, 256);
		mapIcon->SetZPos(5);
		mapIcon->SetShouldScaleImage(true);
		mapIcon->SetMouseInputEnabled(false);
		mapIcon->SetKeyBoardInputEnabled(false);
		mapIcon->SetImage("illustrations/quickplay");
		ImagePanel* mapIconBG = new ImagePanel(holder, "MapImageBG");
		mapIconBG->SetImage("illustrations/bg");
		mapIconBG->SetSize(256, 256);
		mapIconBG->SetZPos(4);
		mapIconBG->SetShouldScaleImage(true);
		mapIconBG->SetMouseInputEnabled(false);
		mapIconBG->SetKeyBoardInputEnabled(false);

		CExLabel* label = new CExLabel(holder, "DescLabel", "#GameType_TFSOLO_Default");
		label->SetContentAlignment(vgui::Label::a_southwest);
		label->SetTextInset(5, 0);
		label->SetFont(hTextFont);
		label->InvalidateLayout(true, true);
		label->SetFgColor(textColor);
		label->SetZPos(10);
		label->SetSize(256, 256);
		label->SetMouseInputEnabled(false);
		label->SetKeyBoardInputEnabled(false);
		//label->SetWrap(true);

		CExLabel* labelShadow = new CExLabel(holder, "DescLabelShadow", "#GameType_TFSOLO_Default");
		labelShadow->SetContentAlignment(vgui::Label::a_southwest);
		labelShadow->SetTextInset(8, 3);
		labelShadow->SetFont(hTextFont);
		labelShadow->InvalidateLayout(true, true);
		labelShadow->SetFgColor(textShadowColor);
		labelShadow->SetZPos(9);
		labelShadow->SetSize(256, 256);
		labelShadow->SetMouseInputEnabled(false);
		labelShadow->SetKeyBoardInputEnabled(false);
		//labelShadow->SetWrap(true);

		label->SetFgColor(textGreenColor);

		CFmtStr1024 fmtModeCommand(
			"mode$%u", 0
		);
		CExButton* mapButton = new CExButton(holder, "ModeButton", "", this, fmtModeCommand);
		mapButton->SetSize(256, 256);
		mapButton->SetZPos(3);
		mapButton->AddActionSignalTarget(this);
		mapButton->SetVisible(true);
		mapButton->PassMouseTicksTo(this, true);
		mapButton->SetArmed(true);
		mapButton->RequestFocus(0);
		MapDesc.InsertOrReplace(V_strdup(fmtModeCommand), V_strdup("#GameType_TFSOLO_Default_Desc"));

		m_pListPanel->AddItem(NULL, holder);

		EditablePanel* EXPholder = new EditablePanel(objParent, "ModeHolderEXP");
		EXPholder->SetSize(256, 256);

		ImagePanel* EXPmapIcon = new ImagePanel(EXPholder, "MapImage");
		EXPmapIcon->SetSize(256, 256);
		EXPmapIcon->SetZPos(5);
		EXPmapIcon->SetShouldScaleImage(true);
		EXPmapIcon->SetMouseInputEnabled(false);
		EXPmapIcon->SetKeyBoardInputEnabled(false);
		EXPmapIcon->SetImage("illustrations/gamemode_operation_gunmettle");
		ImagePanel* EXPmapIconBG = new ImagePanel(EXPholder, "MapImageBG");
		EXPmapIconBG->SetImage("illustrations/bg");
		EXPmapIconBG->SetSize(256, 256);
		EXPmapIconBG->SetZPos(4);
		EXPmapIconBG->SetShouldScaleImage(true);
		EXPmapIconBG->SetMouseInputEnabled(false);
		EXPmapIconBG->SetKeyBoardInputEnabled(false);

		CExLabel* EXPlabel = new CExLabel(EXPholder, "DescLabel", "#GameType_TFSOLO_Explore");
		EXPlabel->SetContentAlignment(vgui::Label::a_southwest);
		EXPlabel->SetTextInset(5, 0);
		EXPlabel->SetFont(hTextFont);
		EXPlabel->InvalidateLayout(true, true);
		EXPlabel->SetFgColor(textColor);
		EXPlabel->SetZPos(10);
		EXPlabel->SetSize(256, 256);
		EXPlabel->SetMouseInputEnabled(false);
		EXPlabel->SetKeyBoardInputEnabled(false);
		//EXPlabel->SetWrap(true);

		CExLabel* EXPlabelShadow = new CExLabel(EXPholder, "DescLabelShadow", "#GameType_TFSOLO_Explore");
		EXPlabelShadow->SetContentAlignment(vgui::Label::a_southwest);
		EXPlabelShadow->SetTextInset(8, 3);
		EXPlabelShadow->SetFont(hTextFont);
		EXPlabelShadow->InvalidateLayout(true, true);
		EXPlabelShadow->SetFgColor(textShadowColor);
		EXPlabelShadow->SetZPos(9);
		EXPlabelShadow->SetSize(256, 256);
		EXPlabelShadow->SetMouseInputEnabled(false);
		EXPlabelShadow->SetKeyBoardInputEnabled(false);
		//EXPlabelShadow->SetWrap(true);

		EXPlabel->SetFgColor(textGreenColor);

		CFmtStr1024 EXPfmtModeCommand(
			"mode$%u", 1
		);
		CExButton* EXPmapButton = new CExButton(EXPholder, "ModeButtonEXP", "", this, EXPfmtModeCommand);
		EXPmapButton->SetSize(256, 256);
		EXPmapButton->SetZPos(3);
		EXPmapButton->AddActionSignalTarget(this);
		EXPmapButton->SetVisible(true);
		EXPmapButton->PassMouseTicksTo(this, true);
		EXPmapButton->SetArmed(true);
		EXPmapButton->RequestFocus(0);
		MapDesc.InsertOrReplace(V_strdup(EXPfmtModeCommand), V_strdup("#GameType_TFSOLO_Explore_Desc"));

		m_pListPanel->AddItem(NULL, EXPholder);

		EditablePanel* MVMholder = new EditablePanel(objParent, "ModeHolderMVM");
		MVMholder->SetSize(256, 256);

		ImagePanel* MVMmapIcon = new ImagePanel(MVMholder, "MapImage");
		MVMmapIcon->SetSize(256, 256);
		MVMmapIcon->SetZPos(5);
		MVMmapIcon->SetShouldScaleImage(true);
		MVMmapIcon->SetMouseInputEnabled(false);
		MVMmapIcon->SetKeyBoardInputEnabled(false);
		MVMmapIcon->SetImage("illustrations/gamemode_mvm");
		ImagePanel* MVMmapIconBG = new ImagePanel(MVMholder, "MapImageBG");
		MVMmapIconBG->SetImage("illustrations/bg");
		MVMmapIconBG->SetSize(256, 256);
		MVMmapIconBG->SetZPos(4);
		MVMmapIconBG->SetShouldScaleImage(true);
		MVMmapIconBG->SetMouseInputEnabled(false);
		MVMmapIconBG->SetKeyBoardInputEnabled(false);

		CExLabel* MVMlabel = new CExLabel(MVMholder, "DescLabel", "#Gametype_MVM");
		MVMlabel->SetContentAlignment(vgui::Label::a_southwest);
		MVMlabel->SetTextInset(5, 0);
		MVMlabel->SetFont(hTextFont);
		MVMlabel->InvalidateLayout(true, true);
		MVMlabel->SetFgColor(textColor);
		MVMlabel->SetZPos(10);
		MVMlabel->SetSize(256, 256);
		MVMlabel->SetMouseInputEnabled(false);
		MVMlabel->SetKeyBoardInputEnabled(false);
		//MVMlabel->SetWrap(true);

		CExLabel* MVMlabelShadow = new CExLabel(MVMholder, "DescLabelShadow", "#Gametype_MVM");
		MVMlabelShadow->SetContentAlignment(vgui::Label::a_southwest);
		MVMlabelShadow->SetTextInset(8, 3);
		MVMlabelShadow->SetFont(hTextFont);
		MVMlabelShadow->InvalidateLayout(true, true);
		MVMlabelShadow->SetFgColor(textShadowColor);
		MVMlabelShadow->SetZPos(9);
		MVMlabelShadow->SetSize(256, 256);
		MVMlabelShadow->SetMouseInputEnabled(false);
		MVMlabelShadow->SetKeyBoardInputEnabled(false);
		//MVMlabelShadow->SetWrap(true);

		MVMlabel->SetFgColor(textGreenColor);

		CFmtStr1024 MVMfmtModeCommand(
			"mvm$%u", 0
		);
		CExButton* MVMmapButton = new CExButton(MVMholder, "ModeButtonMVM", "", this, MVMfmtModeCommand);
		MVMmapButton->SetSize(256, 256);
		MVMmapButton->SetZPos(3);
		MVMmapButton->AddActionSignalTarget(this);
		MVMmapButton->SetVisible(true);
		MVMmapButton->PassMouseTicksTo(this, true);
		MVMmapButton->SetArmed(true);
		MVMmapButton->RequestFocus(0);
		MapDesc.InsertOrReplace(V_strdup(MVMfmtModeCommand), V_strdup("#Gametype_MVM_Desc"));

		m_pListPanel->AddItem(NULL, MVMholder);
		return;
	}

	enum
	{
		OVERRIDE_OFF = 0,
		OVERRIDE_NOMODE,
		OVERRIDE_ARENA,
		OVERRIDE_KOTH,
		OVERRIDE_CTF,
		OVERRIDE_PD,
		OVERRIDE_TFSOLO_MADDASH,
		OVERRIDE_TFSOLO_PROPERTYDAMAGE,
		OVERRIDE_TFSOLO_PROPERTYDEFENSE,
		OVERRIDE_TFSOLO_INFILTRATION,
	};

	if ( m_TitleLabel )
	{
		m_TitleLabel->SetText( map->GetString("name") );
	}

	CUtlVector<ModeOption> possibleModes;

	ModeOption mode0;
	mode0.ModeOverride = OVERRIDE_OFF;
	mode0.MapAlt = NULL_STRING;
	mode0.ModeName = map->GetString("modename");
	mode0.MapMod = NULL;
	mode0.MapOverride = NULL;
	mode0.ModeArt = NULL_STRING;
	possibleModes.AddToTail( mode0 );
	MapMods.AddToTail( mode0 );

	KeyValues* alts = map->FindKey( "alts" );
	if ( alts )
	{
		KeyValues* key = alts->GetFirstSubKey();
		while ( key )
		{
			KeyValues* altmap = maps->FindKey( key->GetName() );
			if ( !altmap || altmap->GetInt( "disabled" ) == 1 )
			{
				key = key->GetNextKey();
				continue;
			}

			ModeOption modemap;
			modemap.ModeOverride = 0;
			modemap.MapAlt = V_strdup( key->GetName() );
			modemap.ModeName = V_strdup( altmap->GetString("modename") );
			modemap.MapMod = NULL;
			modemap.MapOverride = NULL;
			modemap.ModeArt = V_strdup( altmap->GetString("modeart") );

			possibleModes.AddToTail( modemap );
			MapMods.AddToTail( modemap );

			key = key->GetNextKey();
		}
	}

	KeyValues* mods = map->FindKey("mods");
	if ( mods )
	{
		KeyValues* key = mods->GetFirstSubKey();
		while ( key )
		{
			ModeOption modemap;
			modemap.ModeOverride = key->GetInt( "modeoverride" );
			modemap.MapAlt = V_strdup( key->GetString( "mapreplace", m_iszRequestedMap ) );
			modemap.ModeName = V_strdup( key->GetString( "modename", map->GetString( "modename" ) ) );
			modemap.MapMod = V_strdup( key->GetString( "modfile" ) );
			modemap.MapOverride = V_strdup( key->GetString( "overridefile" ) );
			modemap.ModeArt = V_strdup( key->GetString( "modeart" ) );

			possibleModes.AddToTail( modemap );
			MapMods.AddToTail( modemap );

			key = key->GetNextKey();
		}
	}
	if ( alts )
	{
		KeyValues* key = alts->GetFirstSubKey();
		while ( key )
		{
			KeyValues* altmap = maps->FindKey( key->GetName() );
			if ( !altmap || altmap->GetInt( "disabled" ) == 1 )
			{
				key = key->GetNextKey();
				continue;
			}

			KeyValues* altmods = altmap->FindKey("mods");
			if ( altmods )
			{
				KeyValues* akey = altmods->GetFirstSubKey();
				while ( akey )
				{
					ModeOption modemap;
					modemap.ModeOverride = akey->GetInt( "modeoverride" );
					modemap.MapAlt = V_strdup( akey->GetString( "mapreplace", altmap->GetName() ) );
					modemap.ModeName = V_strdup( akey->GetString( "modename", altmap->GetString( "modename" ) ) );
					modemap.MapMod = V_strdup( akey->GetString( "modfile" ) );
					modemap.MapOverride = V_strdup( akey->GetString( "overridefile" ) );
					modemap.ModeArt = V_strdup( akey->GetString( "modeart" ) );

					possibleModes.AddToTail( modemap );
					MapMods.AddToTail( modemap );

					akey = akey->GetNextKey();
				}
			}

			key = key->GetNextKey();
		}
	}

	KeyValues* tags = map->FindKey("tags");
	if ( tags )
	{
		if ( tags->GetInt( "allow_arena" ) == 1 )
		{
			ModeOption mode2;
			mode2.ModeOverride = OVERRIDE_ARENA;
			mode2.MapAlt = NULL_STRING;
			mode2.ModeName = "#Gametype_Arena";
			mode2.MapMod = NULL;
			mode2.MapOverride = NULL;
			mode2.ModeArt = NULL_STRING;
			possibleModes.AddToTail( mode2 );
			MapMods.AddToTail( mode2 );
		}
		if ( tags->GetInt( "allow_koth" ) == 1 )
		{
			ModeOption mode3;
			mode3.ModeOverride = OVERRIDE_KOTH;
			mode3.MapAlt = NULL_STRING;
			mode3.ModeName = "#Gametype_Koth";
			mode3.MapMod = NULL;
			mode3.MapOverride = NULL;
			mode3.ModeArt = NULL_STRING;
			possibleModes.AddToTail( mode3 );
			MapMods.AddToTail( mode3 );
		}
		if ( tags->GetInt( "allow_ctf" ) == 1 )
		{
			ModeOption mode4;
			mode4.ModeOverride = OVERRIDE_CTF;
			mode4.MapAlt = NULL_STRING;
			mode4.ModeName = "#Gametype_CTF";
			mode4.MapMod = NULL;
			mode4.MapOverride = NULL;
			mode4.ModeArt = NULL_STRING;
			possibleModes.AddToTail( mode4 );
			MapMods.AddToTail( mode4 );
		}
		if ( tags->GetInt( "allow_pd" ) == 1 )
		{
			ModeOption mode5;
			mode5.ModeOverride = OVERRIDE_PD;
			mode5.MapAlt = NULL_STRING;
			mode5.ModeName = "#Gametype_PlayerDestruction";
			mode5.MapMod = NULL;
			mode5.MapOverride = NULL;
			mode5.ModeArt = NULL_STRING;
			possibleModes.AddToTail( mode5 );
			MapMods.AddToTail( mode5 );
		}
		if ( tags->GetInt( "allow_tfsolo_md" ) == 1 )
		{
			ModeOption mode6;
			mode6.ModeOverride = OVERRIDE_TFSOLO_MADDASH;
			mode6.MapAlt = NULL_STRING;
			mode6.ModeName = "#GameType_TFSOLO_MD";
			mode6.MapMod = NULL;
			mode6.MapOverride = NULL;
			mode6.ModeArt = NULL_STRING;
			possibleModes.AddToTail( mode6 );
			MapMods.AddToTail( mode6 );
		}
		if ( tags->GetInt( "allow_tfsolo_inf" ) == 1 )
		{
			ModeOption mode7;
			mode7.ModeOverride = OVERRIDE_TFSOLO_INFILTRATION;
			mode7.MapAlt = NULL_STRING;
			mode7.ModeName = "#GameType_TFSOLO_INF";
			mode7.MapMod = NULL;
			mode7.MapOverride = NULL;
			mode7.ModeArt = NULL_STRING;
			possibleModes.AddToTail( mode7 );
			MapMods.AddToTail( mode7 );
		}
		if ( tags->GetInt( "allow_tfsolo_pda" ) == 1 )
		{
			ModeOption mode8;
			mode8.ModeOverride = OVERRIDE_TFSOLO_PROPERTYDAMAGE;
			mode8.MapAlt = NULL_STRING;
			mode8.ModeName = "#GameType_TFSOLO_PDA";
			mode8.MapMod = NULL;
			mode8.MapOverride = NULL;
			mode8.ModeArt = NULL_STRING;
			possibleModes.AddToTail( mode8 );
			MapMods.AddToTail( mode8 );
		}
		if ( tags->GetInt( "allow_tfsolo_pde" ) == 1 )
		{
			ModeOption mode9;
			mode9.ModeOverride = OVERRIDE_TFSOLO_PROPERTYDEFENSE;
			mode9.MapAlt = NULL_STRING;
			mode9.ModeName = "#GameType_TFSOLO_PDE";
			mode9.MapMod = NULL;
			mode9.MapOverride = NULL;
			mode9.ModeArt = NULL_STRING;
			possibleModes.AddToTail( mode9 );
			MapMods.AddToTail( mode9 );
		}
		if ( tags->GetInt( "block_tfsolo_explore" ) != 1 )
		{
			ModeOption mode10;
			mode10.ModeOverride = OVERRIDE_NOMODE;
			mode10.MapAlt = NULL_STRING;
			mode10.ModeName = "#GameType_TFSOLO_Explore";
			mode10.MapMod = NULL;
			mode10.MapOverride = NULL;
			mode10.ModeArt = NULL_STRING;
			possibleModes.AddToTail( mode10 );
			MapMods.AddToTail( mode10 );
		}
	}

	bool bFirstItem = false;

	FOR_EACH_VEC( possibleModes, a )
	{
		ModeOption mode = possibleModes[a];

		EditablePanel* holder = new EditablePanel(objParent, "ModeHolder");
		holder->SetSize(256, 256);

		ImagePanel* mapIcon = new ImagePanel(holder, "MapImage");
		mapIcon->SetSize(256, 256);
		mapIcon->SetZPos(5);
		mapIcon->SetShouldScaleImage(true);
		mapIcon->SetMouseInputEnabled(false);
		mapIcon->SetKeyBoardInputEnabled(false);
		if ( mode.ModeArt && mode.ModeArt[0] )
		{
			mapIcon->SetImage(mode.ModeArt);
		}
		else if ( !stricmp(mode.ModeName, "#Gametype_Arena") )
		{
			mapIcon->SetImage("illustrations/training_offlinepractice");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_CP"))
		{
			mapIcon->SetImage("illustrations/gamemode_cp");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_AttackDefense"))
		{
			mapIcon->SetImage("illustrations/gamemode_attackdefend");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_CTF"))
		{
			mapIcon->SetImage("illustrations/gamemode_ctf");
		}
		else if (!stricmp(mode.ModeName, "#GameType_Powerup"))
		{
			mapIcon->SetImage("illustrations/gamemode_powerup");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_Koth"))
		{
			mapIcon->SetImage("illustrations/gamemode_koth");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_Passtime"))
		{
			mapIcon->SetImage("illustrations/gamemode_passtime");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_Escort"))
		{
			mapIcon->SetImage("illustrations/gamemode_payload");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_EscortRace"))
		{
			mapIcon->SetImage("illustrations/gamemode_payloadrace");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_SD"))
		{
			mapIcon->SetImage("illustrations/gamemode_sd");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_TerritorialControl"))
		{
			mapIcon->SetImage("illustrations/gamemode_cp");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_MVM"))
		{
			mapIcon->SetImage("illustrations/gamemode_mvm");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_RobotDestruction"))
		{
			mapIcon->SetImage("illustrations/gamemode_robotdestruction_beta");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_Training"))
		{
			mapIcon->SetImage("illustrations/training_offlinepractice");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_PlayerDestruction"))
		{
			mapIcon->SetImage("illustrations/training_offlinepractice");
		}
		else if (!stricmp(mode.ModeName, "#GameType_Medieval"))
		{
			mapIcon->SetImage("illustrations/gamemode_attackdefend");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_TOW"))
		{
			mapIcon->SetImage("illustrations/gamemode_payload");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_VSH"))
		{
			mapIcon->SetImage("illustrations/gamemode_operation_gunmettle");
		}
		else if (!stricmp(mode.ModeName, "#Gametype_ZI"))
		{
			mapIcon->SetImage("illustrations/gamemode_halloween");
		}
		else if (!stricmp(mode.ModeName, "#GameType_TFSOLO_MD"))
		{
			mapIcon->SetImage("illustrations/gamemode_sd");
		}
		else if (!stricmp(mode.ModeName, "#GameType_TFSOLO_INF"))
		{
			mapIcon->SetImage("illustrations/gamemode_sd");
		}
		else if (!stricmp(mode.ModeName, "#GameType_TFSOLO_PDA"))
		{
			mapIcon->SetImage("illustrations/training_offlinepractice");
		}
		else if (!stricmp(mode.ModeName, "#GameType_TFSOLO_PDE"))
		{
			mapIcon->SetImage("illustrations/training_offlinepractice");
		}
		else if (!stricmp(mode.ModeName, "#GameType_TFSOLO_FORT"))
		{
			mapIcon->SetImage("illustrations/gamemode_cp");
		}
		else if (!stricmp(mode.ModeName, "#GameType_TFSOLO_CV"))
		{
			mapIcon->SetImage("illustrations/gamemode_payload");
		}
		else if (!stricmp(mode.ModeName, "#GameType_TFSOLO_CVR"))
		{
			mapIcon->SetImage("illustrations/gamemode_payloadrace");
		}
		else if (!stricmp(mode.ModeName, "#GameType_TFSOLO_MercMode"))
		{
			mapIcon->SetImage("illustrations/training_offlinepractice");
		}
		else if (!stricmp(mode.ModeName, "#GameType_TFSOLO_Explore"))
		{
			mapIcon->SetImage("illustrations/gamemode_operation_gunmettle");
		}
		else
		{
			mapIcon->SetImage("illustrations/quickplay");
		}
		ImagePanel* mapIconBG = new ImagePanel(holder, "MapImageBG");
		mapIconBG->SetImage("illustrations/bg");
		mapIconBG->SetSize(256, 256);
		mapIconBG->SetZPos(4);
		mapIconBG->SetShouldScaleImage(true);
		mapIconBG->SetMouseInputEnabled(false);
		mapIconBG->SetKeyBoardInputEnabled(false);

		CExLabel* label = new CExLabel(holder, "DescLabel", mode.ModeName);
		label->SetContentAlignment(vgui::Label::a_southwest);
		label->SetTextInset(5, 0);
		label->SetFont(hTextFont);
		label->InvalidateLayout(true, true);
		label->SetFgColor(textColor);
		label->SetZPos(10);
		label->SetSize(256, 256);
		label->SetMouseInputEnabled(false);
		label->SetKeyBoardInputEnabled(false);
		//label->SetWrap(true);

		CExLabel* labelShadow = new CExLabel(holder, "DescLabelShadow", mode.ModeName);
		labelShadow->SetContentAlignment(vgui::Label::a_southwest);
		labelShadow->SetTextInset(8, 3);
		labelShadow->SetFont(hTextFont);
		labelShadow->InvalidateLayout(true, true);
		labelShadow->SetFgColor(textShadowColor);
		labelShadow->SetZPos(9);
		labelShadow->SetSize(256, 256);
		labelShadow->SetMouseInputEnabled(false);
		labelShadow->SetKeyBoardInputEnabled(false);
		//labelShadow->SetWrap(true);

		if ( mode.ModeOverride == 0 )
		{
			label->SetFgColor( textGreenColor );
		}
		if ( ( mode.MapMod && mode.MapMod[0] ) || ( mode.MapOverride && mode.MapOverride[0] ) )
		{
			label->SetFgColor( textYellowColor );
		}

		if ( mode.ModeOverride != 0 || ( mode.MapMod && mode.MapMod[0] ) || ( mode.MapOverride && mode.MapOverride[0] ) )
		{
			CExLabel* statelabel = new CExLabel(holder, "StateLabel", "MOD");
			statelabel->SetContentAlignment(vgui::Label::a_northeast);
			statelabel->SetTextInset(5, 0);
			statelabel->SetFont(hTextFont);
			statelabel->InvalidateLayout(true, true);
			if ( ( mode.MapMod && mode.MapMod[0] ) || ( mode.MapOverride && mode.MapOverride[0] ) )
			{
				statelabel->SetFgColor(textYellowColor);
				statelabel->SetText("MOD");
			}
			else
			{
				statelabel->SetFgColor(textColor);
				statelabel->SetText("AUTOMOD");
			}
			statelabel->SetZPos(10);
			statelabel->SetSize(256, 192);
			statelabel->SetMouseInputEnabled(false);
			statelabel->SetKeyBoardInputEnabled(false);

			CExLabel* statelabelShadow = new CExLabel(holder, "UnplayedLabelShadow", "MOD");
			statelabelShadow->SetContentAlignment(vgui::Label::a_northeast);
			statelabelShadow->SetTextInset(8, 3);
			statelabelShadow->SetFont(hTextFont);
			statelabelShadow->InvalidateLayout(true, true);
			statelabelShadow->SetFgColor(textShadowColor);
			if ( ( mode.MapMod && mode.MapMod[0] ) || ( mode.MapOverride && mode.MapOverride[0] ) )
			{
				statelabelShadow->SetText("MOD");
			}
			else
			{
				statelabelShadow->SetText("AUTOMOD");
			}
			statelabelShadow->SetZPos(9);
			statelabelShadow->SetSize(256, 192);
			statelabelShadow->SetMouseInputEnabled(false);
			statelabelShadow->SetKeyBoardInputEnabled(false);
		}

		CFmtStr1024 fmtModeDesc(
			"%s_Desc", mode.ModeName
		);

		if ( ( mode.MapMod && mode.MapMod[0] ) || ( mode.MapOverride && mode.MapOverride[0] ) )
		{
			CFmtStr1024 fmtModeCommand(
				"mod$%u", a
			);
			CExButton* mapButton = new CExButton(holder, "ModeButton", "", this, fmtModeCommand);
			mapButton->SetSize(256, 256);
			mapButton->SetZPos(3);
			mapButton->AddActionSignalTarget(this);
			mapButton->SetVisible(true);
			mapButton->PassMouseTicksTo(this, true);
			if (!bFirstItem)
			{
				mapButton->SetArmed(true);
				mapButton->RequestFocus(0);
				bFirstItem = true;
			}
			MapDesc.InsertOrReplace(V_strdup(fmtModeCommand), V_strdup(fmtModeDesc));
		}
		else if ( mode.ModeOverride == 0 && mode.MapAlt && mode.MapAlt[0] )
		{
			CFmtStr1024 fmtModeCommand(
				"map$%s", mode.MapAlt
			);
			CExButton* mapButton = new CExButton(holder, "ModeButton", "", this, fmtModeCommand);
			mapButton->SetSize(256, 256);
			mapButton->SetZPos(3);
			mapButton->AddActionSignalTarget(this);
			mapButton->SetVisible(true);
			mapButton->PassMouseTicksTo(this, true);
			if (!bFirstItem)
			{
				mapButton->SetArmed(true);
				mapButton->RequestFocus(0);
				bFirstItem = true;
			}
			MapDesc.InsertOrReplace(V_strdup(fmtModeCommand), V_strdup(fmtModeDesc));
		}
		else
		{
			if ( !stricmp( mode.ModeName, "#Gametype_MVM" ) )
			{
				CFmtStr1024 fmtMvmCommand(
					"mvm$%u", mode.ModeOverride
				);
				CExButton* mapButton = new CExButton(holder, "ModeButton", "", this, fmtMvmCommand);
				mapButton->SetSize(256, 256);
				mapButton->SetZPos(3);
				mapButton->AddActionSignalTarget(this);
				mapButton->SetVisible(true);
				mapButton->PassMouseTicksTo(this, true);
				if (!bFirstItem)
				{
					mapButton->SetArmed(true);
					mapButton->RequestFocus(0);
					bFirstItem = true;
				}
				MapDesc.InsertOrReplace(V_strdup(fmtMvmCommand), V_strdup(fmtModeDesc));
			}
			else 
			{
				CFmtStr1024 fmtModeCommand(
					"mode$%u", mode.ModeOverride
				);
				CExButton* mapButton = new CExButton(holder, "ModeButton", "", this, fmtModeCommand);
				mapButton->SetSize(256, 256);
				mapButton->SetZPos(3);
				mapButton->AddActionSignalTarget(this);
				mapButton->SetVisible(true);
				mapButton->PassMouseTicksTo(this, true);
				if (!bFirstItem)
				{
					mapButton->SetArmed(true);
					mapButton->RequestFocus(0);
					bFirstItem = true;
				}
				MapDesc.InsertOrReplace(V_strdup(fmtModeCommand), V_strdup(fmtModeDesc));
			}
		}

		m_pListPanel->AddItem(NULL, holder);
	}

	KeyValues* save = TFInventoryManager()->GetSaveData();
	KeyValues* saveMaps = NULL;
	KeyValues* saveMap = NULL;
	if ( save )
	{
		saveMaps = save->FindKey( "Maps" );
		if ( saveMaps )
		{
			saveMap = saveMaps->FindKey( m_iszRequestedMap );
			if ( saveMap )
			{
				if ( saveMap->GetInt("Fav") == 0 )
				{
					m_FavButton->SetText("#TFSOLO_CustomMatch_AddToFav");
				}
				else 
				{
					m_FavButton->SetText("#TFSOLO_CustomMatch_RemoveFav");
				}
			}
		}
	}
	
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchModeDialog::OnCursorEnteredButton( KeyValues* data )
{
	const char* key = data->GetString( "command" );
	auto keyind = MapDesc.Find( key );
	if ( keyind != MapDesc.InvalidIndex() )
	{
		m_DescLabel->SetText( MapDesc[keyind] );
	}
	else
	{
		m_DescLabel->SetText( "" );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchModeDialog::DestroyControls()
{
	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchModeDialog::Deploy( const char* map )
{
	m_iszRequestedMap = V_strdup(map);
	
	CreateControls();

	SetVisible(true);
	MakePopup();
	MoveToFront();
	SetKeyBoardInputEnabled(true);
	SetMouseInputEnabled(true);
	TFModalStack()->PushModal(this);

	// Center it, keeping requested size
	int x, y, ww, wt, wide, tall;
	vgui::surface()->GetWorkspaceBounds(x, y, ww, wt);
	GetSize(wide, tall);
	SetPos(x + ((ww - wide) / 2), y + ((wt - tall) / 2));
}

enum CustomMatchMapCategory
{
	MapCategory_Default = 0,
	MapCategory_Favorites,

	MapCategory_CP,
	MapCategory_KOTH,
	MapCategory_ARENA,
	MapCategory_AD,
	MapCategory_CTF,
	MapCategory_PL,
	MapCategory_PLR,
	MapCategory_MVM,
	MapCategory_PASS,
	MapCategory_PD,
	MapCategory_VSH,
	MapCategory_ZI,

	MapCategory_Workshop_TF2,
	
	MapCategory_MAX,

	MapCategory_Workshop,
	MapCategory_TFSOLO,
	MapCategory_Hallow,
	MapCategory_Xmas,

	MapCategory_Workshop_TF2GR,
	MapCategory_Workshop_CF,
	MapCategory_TF2C,
	MapCategory_Workshop_TF2C,
};


//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFCustomMatchMapDialog::CTFCustomMatchMapDialog(vgui::Panel* parent) : BaseClass(NULL, "TFCustomMatchMapDialog")
{
	// Need to use the clientscheme (we're not parented to a clientscheme'd panel)
	vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx(enginevgui->GetPanel(PANEL_CLIENTDLL), "resource/ClientScheme.res", "ClientScheme");
	SetScheme(scheme);
	SetProportional(true);

	m_pListPanel = new vgui::PanelListPanel(this, "PanelListPanel");
	m_iSelectedCategory = RandomInt( MapCategory_CP, MapCategory_ZI );

	m_pToolTip = new CTFTextToolTip(this);
	m_pToolTipEmbeddedPanel = new vgui::EditablePanel(this, "TooltipPanel");
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled(false);
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled(false);
	m_pToolTip->SetEmbeddedPanel(m_pToolTipEmbeddedPanel);
	m_pToolTip->SetTooltipDelay(0);

	m_pNameFilterTextEntry = new vgui::TextEntry(this, "NameFilterTextEntry");
	if (m_pNameFilterTextEntry)
	{
		m_pNameFilterTextEntry->AddActionSignalTarget(this);
	}

	m_iszRequestedMap = "";

	m_pCategoryList = new vgui::ComboBox( this, "MapCategoryList", MapCategory_MAX, false );
	m_pCategoryList->AddItem("#Store_Filter_All", NULL);
	m_pCategoryList->AddItem("#MapCategory_Favorites", NULL);

	m_pCategoryList->AddItem("#Gametype_CP", NULL);
	m_pCategoryList->AddItem("#Gametype_Koth", NULL);
	m_pCategoryList->AddItem("#Gametype_Arena", NULL);
	m_pCategoryList->AddItem("#Gametype_AttackDefense", NULL);
	m_pCategoryList->AddItem("#Gametype_CTF", NULL);
	m_pCategoryList->AddItem("#Gametype_Escort", NULL);
	m_pCategoryList->AddItem("#Gametype_EscortRace", NULL);
	m_pCategoryList->AddItem("#Gametype_MVM", NULL);
	m_pCategoryList->AddItem("#Gametype_Passtime", NULL);
	m_pCategoryList->AddItem("#Gametype_PlayerDestruction", NULL);
	m_pCategoryList->AddItem("#Gametype_VSH", NULL);
	m_pCategoryList->AddItem("#Gametype_ZI", NULL);

	//m_pCategoryList->AddItem("#Gametype_Halloween", NULL);
	//m_pCategoryList->AddItem("#Gametype_Smissmas", NULL);

	//m_pCategoryList->AddItem("#TFSOLO_WorkshopSource_Mod", NULL);
	m_pCategoryList->AddItem("#TFSOLO_WorkshopSource_TF2", NULL);
	/*
	if ( SteamApps()->BIsAppInstalled( 3826520 ) )
	{
		m_pCategoryList->AddItem("#TFSOLO_WorkshopSource_TF2GR", NULL);
	}
	else
	{
		m_pCategoryList->AddItem("#TFSOLO_WorkshopSource_TF2GR_B", NULL);
	}
	*/
	/*
	if ( SteamApps()->BIsAppInstalled( 3768450 ) )
	{
		m_pCategoryList->AddItem("#TFSOLO_WorkshopSource_CF", NULL);
	}
	else
	{
		m_pCategoryList->AddItem("#TFSOLO_WorkshopSource_CF_B", NULL);
	}
	*/
	if ( SteamApps()->BIsAppInstalled( 3545060 ) )
	{
		//m_pCategoryList->AddItem("#TFSOLO_MapSource_TF2C", NULL);
		//m_pCategoryList->AddItem("#TFSOLO_WorkshopSource_TF2C", NULL);
	}
	else
	{
		//m_pCategoryList->AddItem("#TFSOLO_MapSource_TF2C_B", NULL);
		//m_pCategoryList->AddItem("#TFSOLO_WorkshopSource_TF2C_B", NULL);
	}
	m_pCategoryList->SilentActivateItemByRow( m_iSelectedCategory );
	m_pCategoryList->AddActionSignalTarget( this );

	// 	MoveToCenterOfScreen();
	// 	SetSizeable( false );
	// 	SetDeleteSelfOnClose( true );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFCustomMatchMapDialog::~CTFCustomMatchMapDialog()
{

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMapDialog::ApplySchemeSettings(vgui::IScheme* pScheme)
{
	BaseClass::ApplySchemeSettings(pScheme);

	LoadControlSettings("resource/ui/TFCustomMatchMapDialog.res");
	m_pListPanel->SetFirstColumnWidth(0);

	CreateControls();
}

bool CTFCustomMatchMapDialog::DoesMapPassSearchFilter( const char* pszMapName, const char* pszMapFile, const wchar_t* wszFilter )
{
	if ( wszFilter && *wszFilter && pszMapName && pszMapFile )
	{
		wchar_t wszNameBuffer[ 4096 ] = L"";
		V_UTF8ToUnicode( pszMapName, wszNameBuffer, 4096 );
		V_wcslower( wszNameBuffer );

		wchar_t wszBuffer[ 4096 ] = L"";
		V_UTF8ToUnicode( pszMapFile, wszBuffer, 4096 );
		V_wcslower( wszBuffer );

		if ( !wcsstr( wszBuffer, wszFilter ) && !wcsstr( wszNameBuffer, wszFilter ) )
		{
			return false;
		}
	}

	return true;
}

void CTFCustomMatchMapDialog::OnTextChanged( KeyValues* data )
{
	Panel* pPanel = reinterpret_cast<vgui::Panel*>( data->GetPtr("panel") );

	vgui::ComboBox* pComboBox = dynamic_cast<vgui::ComboBox*>( pPanel );
	if ( pComboBox && m_pCategoryList )
	{
		m_iSelectedCategory = m_pCategoryList->GetActiveItem();
		CreateControls();
	}

	vgui::TextEntry *pTextEntry = dynamic_cast<vgui::TextEntry *>( pPanel );
	if ( pTextEntry )
	{
		if ( pTextEntry == m_pNameFilterTextEntry )
		{
			m_wNameFilter.RemoveAll();
			if ( m_pNameFilterTextEntry->GetTextLength() )
			{
				m_wNameFilter.EnsureCount( m_pNameFilterTextEntry->GetTextLength() + 1 );
				m_pNameFilterTextEntry->GetText( m_wNameFilter.Base(), m_wNameFilter.Count() * sizeof(wchar_t) );
				V_wcslower( m_wNameFilter.Base() );
			}
			CreateControls();
			return;
		}
	}
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMapDialog::ApplySettings(KeyValues* inResourceData)
{
	BaseClass::ApplySettings(inResourceData);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMapDialog::OnClose()
{
	BaseClass::OnClose();

	ConVarRef cl_loadingimage_override("cl_loadingimage_override");
	cl_loadingimage_override.SetValue("");
	ConVarRef cl_loadingimage_map("cl_loadingimage_map");
	cl_loadingimage_map.SetValue(0);

	TFModalStack()->PopModal(this);
	MarkForDeletion();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *command - 
//-----------------------------------------------------------------------------
void CTFCustomMatchMapDialog::OnCommand(const char* command)
{
	if ( !stricmp( command, "Ok" ) )
	{
		if ( g_pTFCustomMatchModeDialog.Get() == NULL )
		{
			g_pTFCustomMatchModeDialog = vgui::SETUP_PANEL( new CTFCustomMatchModeDialog( NULL ) );
		}
		g_pTFCustomMatchModeDialog->m_iLastCategory = m_iSelectedCategory;
		g_pTFCustomMatchModeDialog->Deploy( m_iszRequestedMap );

		OnClose();
		return;
	}
	else if ( !stricmp( command, "Close" ) )
	{
		OnClose();
		return;
	}
	else if ( !V_strnicmp(command, "map$", 4) )
	{
		CUtlStringList outStr;
		V_SplitString(command, "$", outStr);
		m_iszRequestedMap = V_strdup(outStr[1]);

		if (g_pTFCustomMatchModeDialog.Get() == NULL)
		{
			g_pTFCustomMatchModeDialog = vgui::SETUP_PANEL( new CTFCustomMatchModeDialog( NULL ) );
		}
		g_pTFCustomMatchModeDialog->m_iLastCategory = m_iSelectedCategory;
		g_pTFCustomMatchModeDialog->Deploy( m_iszRequestedMap );

		OnClose();
		return;
	}

	BaseClass::OnCommand(command);
}

void CTFCustomMatchMapDialog::OnKeyCodeTyped(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (code == KEY_ESCAPE)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodeTyped(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMapDialog::OnKeyCodePressed(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (GetBaseButtonCode(code) == KEY_XBUTTON_B || GetBaseButtonCode(code) == STEAMCONTROLLER_B || GetBaseButtonCode(code) == STEAMCONTROLLER_START)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodePressed(code);
	}
}

struct CTFCustomMatchMapInfo
{
	const char* m_Name;
	const char* m_ModeName;
	const char* m_ThumbArt;
	const char* m_LoadArt;
	const char* m_MapFile;
	bool m_IsWorkshop;
	bool m_IsUnsupported;
	const char* m_StateText;
	int m_MapState;
};

int TFCustomMatchMapSort( CTFCustomMatchMapInfo const* p1, CTFCustomMatchMapInfo const* p2 )
{
	if ( p1->m_IsUnsupported == p2->m_IsUnsupported )
	{
		return -V_strcmp( (p2)->m_Name, (p1)->m_Name );
	}
	else
	{
		if ( p1->m_IsUnsupported && !p2->m_IsUnsupported )
		{
			return 1;
		}
		else
		{
			return -1;
		}
	}
}

const char *GetUnsupportedMapDisplayName( const char *mapName, bool bTitleCase /* = false */ )
{
	static char szDisplayName[256];
	char szTempName[256];
	const char *pszSrc = NULL;

	szDisplayName[0] = '\0';

	if ( !mapName )
		return szDisplayName;

	Q_strncpy( szTempName, mapName, sizeof( szTempName ) );
	Q_strlower( szTempName );
	pszSrc = szTempName;

	char *pszFinal = Q_strstr( pszSrc, "_final" );
	if ( pszFinal )
	{
		// truncate the _final (or _final1) part of the filename if it's at the end of the name
		char *pszNextChar = pszFinal + Q_strlen( "_final" );
		if ( pszNextChar )
		{
			if ( ( *pszNextChar == '\0' ) ||
				 ( ( *pszNextChar == '1' ) && ( *(pszNextChar+1) == '\0' ) ) )
			{
				*pszFinal = '\0';
			}
		}
	}

	char* pszWorkshop = Q_strstr( pszSrc, "_workshop" );
	if ( pszWorkshop )
	{
		char* pszNextChar = pszWorkshop + Q_strlen( "_workshop" );
		if ( pszNextChar )
		{
			if ( ( *pszNextChar == '\0' ) ||
				 ( ( *pszNextChar == '1' ) && ( *(pszNextChar+1) == '\0' ) ) )
			{
				*pszWorkshop = '\0';
			}
		}
	}

	char* pszBsp = Q_strstr( pszSrc, ".bsp" );
	if ( pszBsp )
	{
		char* pszNextChar = pszBsp + Q_strlen( ".bsp" );
		if ( pszNextChar )
		{
			if ( ( *pszNextChar == '\0' ) ||
				 ( ( *pszNextChar == '1' ) && ( *(pszNextChar+1) == '\0' ) ) )
			{
				*pszBsp = '\0';
			}
		}
	}

	// Our workshop maps will be of the format workshop/cp_somemap.ugc12345
	const char szWorkshop[] = "workshop/";
	if ( V_strncmp( pszSrc, szWorkshop, sizeof( szWorkshop ) - 1 ) == 0 )
	{
		pszSrc += sizeof( szWorkshop ) - 1;
		char *pszUGC = V_strstr( pszSrc, ".ugc" );
		int nUGCLen = pszUGC ? strlen( pszUGC ) : 0;
		if ( pszUGC && nUGCLen > 4 )
		{
			int i;
			for ( i = 4; i < nUGCLen; i ++ )
			{
				if ( pszUGC[i] < '0' || pszUGC[i] > '9' )
				{
					break;
				}
			}

			if ( i == nUGCLen )
			{
				*pszUGC = '\0';
			}
		}
	}

	// we haven't found a "friendly" map name, so let's just clean up what we have
	if ( !Q_strncmp( pszSrc, "cp_", 3 ) ||
		 !Q_strncmp( pszSrc, "tc_", 3 ) ||
		 !Q_strncmp( pszSrc, "pl_", 3 ) ||
		 !Q_strncmp( pszSrc, "ad_", 3 ) ||
		 !Q_strncmp( pszSrc, "sd_", 3 ) || 
		 !Q_strncmp( pszSrc, "rd_", 3 ) ||
		 !Q_strncmp( pszSrc, "zi_", 3 ) ||
		 !Q_strncmp( pszSrc, "pd_", 3 ) )
	{
		pszSrc +=  3;
	}
	else if ( !Q_strncmp( pszSrc, "ctf_", 4 ) ||
			  !Q_strncmp( pszSrc, "vsh_", 4 ) ||
			  !Q_strncmp( pszSrc, "htf_", 4 ) ||
		      !Q_strncmp( pszSrc, "plr_", 4 ) )
	{
		pszSrc +=  4;
	}
	else if ( !Q_strncmp( szTempName, "koth_", 5 ) ||
			  !Q_strncmp( szTempName, "merc_", 5 ) ||
			  !Q_strncmp( szTempName, "pass_", 5 ) )
	{
		pszSrc +=  5;
	}
#ifdef TF_RAID_MODE
	else if ( !Q_strncmp( pszSrc, "raid_", 5 ) )
	{
		pszSrc +=  5;
	}
#endif // TF_RAID_MODE
	else if ( !Q_strncmp( pszSrc, "mvm_", 4 ) )
	{
		pszSrc +=  4;
	}
	else if ( !Q_strncmp( pszSrc, "arena_", 6 ) )
	{
		pszSrc +=  6;
	}

	Q_strncpy( szDisplayName, pszSrc, sizeof( szDisplayName ) );

	// replace underscores with spaces
	for ( char *pszUnderscore = szDisplayName ; pszUnderscore != NULL && *pszUnderscore != 0 ; pszUnderscore++ )
	{
		// Replace it with a space
		if ( *pszUnderscore == '_' )
		{
			*pszUnderscore = ' ';
		}
	}

	if ( bTitleCase )
	{
		V_strtitlecase( szDisplayName );
	}
	else
	{
		// Default behavior - tf maps are LOUD
		Q_strupr( szDisplayName );
	}

	return szDisplayName;
}

bool CheckUnsupportedMapName( const char* mapName, int category )
{
	switch ( category )
	{
		default:
			return false;
		case MapCategory_Default:
		case MapCategory_Workshop_TF2:
			return true;
		case MapCategory_ARENA:
		{
			if ( !Q_strncmp( mapName, "arena_", 6 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_CP:
		{
			if ( !Q_strncmp( mapName, "cp_", 3 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_CTF:
		{
			if ( !Q_strncmp( mapName, "ctf_", 4 ) )
			{
				return true;
			}
			if ( !Q_strncmp( mapName, "htf_", 4 ) )
			{
				return true;
			}
			if ( !Q_strncmp( mapName, "kotf_", 5 ) )
			{
				return true;
			}
			if ( !Q_strncmp( mapName, "rd_", 3 ) )
			{
				return true;
			}
			if ( !Q_strncmp( mapName, "sd_", 3 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_KOTH:
		{
			if ( !Q_strncmp( mapName, "koth_", 5 ) )
			{
				return true;
			}
			if ( !Q_strncmp( mapName, "2koth_", 6 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_MVM:
		{
			if ( !Q_strncmp( mapName, "mvm_", 4 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_PASS:
		{
			if ( !Q_strncmp( mapName, "pass_", 5 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_PD:
		{
			if ( !Q_strncmp( mapName, "pd_", 3 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_PL:
		{
			if ( !Q_strncmp( mapName, "pl_", 3 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_PLR:
		{
			if ( !Q_strncmp( mapName, "plr_", 4 ) )
			{
				return true;
			}
			if ( !Q_strncmp( mapName, "tow_", 4 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_VSH:
		{
			if ( !Q_strncmp( mapName, "vsh_", 4 ) )
			{
				return true;
			}
			return false;
		}
		case MapCategory_ZI:
		{
			if ( !Q_strncmp( mapName, "zi_", 3 ) )
			{
				return true;
			}
			return false;
		}
	}
	return false;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMapDialog::CreateControls()
{
	DestroyControls();

	enum MapState
	{
		MapState_Open = 0,
		MapState_Visited = 1,
		MapState_Locked = 2,
		MapState_Hidden = 3,
		MapState_LockedVisible = 4,
		MapState_Mystery = 5,
		MapState_Unsupported = 6,
	};

	Panel* objParent = m_pListPanel;

	IScheme* pScheme = scheme()->GetIScheme(GetScheme());
	vgui::HFont hTextFont = pScheme->GetFont("HudFontSmallestBold", true);
	Color tanDark = pScheme->GetColor("TanDark", Color(255, 0, 0, 255));
	Color textColor = Color(255, 255, 255, 255);
	Color textNewColor = Color(255, 255, 0, 255);
	Color textClearColor = Color(0, 255, 0, 255);
	Color textShadowColor = Color(0, 0, 0, 255);
	Color textRedColor = Color(255, 0, 0, 255);

	bool bShowDisabled = false;
	bool bShowUnsupported = false;
	ConVarRef tfsolo_quickplay_show_disabled( "tfsolo_quickplay_show_disabled" );
	ConVarRef tfsolo_quickplay_show_unsupported( "tfsolo_quickplay_show_unsupported" );
	if ( tfsolo_quickplay_show_disabled.GetBool() )
	{
		bShowDisabled = true;
	}
	if ( tfsolo_quickplay_show_unsupported.GetBool() )
	{
		bShowUnsupported = true;
	}

	CUtlVector<CTFCustomMatchMapInfo> mapSort;
	CUtlVector<CUtlString> mapDupeCheck;

	KeyValuesAD config("maps_config");
	if ( !config->LoadFromFile( g_pFullFileSystem, TFSOLO_CUSTOM_MATCH_MAPS_FILE, "GAME" ) )
	{
		Msg("Unable to parse maps_config.txt into keyvalues.\n");
		return;
	}
	KeyValuesAD workshopConfig("workshop");
	if ( !workshopConfig->LoadFromFile( g_pFullFileSystem, TFSOLO_WORKSHOP_CACHE_FILE, "GAME" ) )
	{
		DevMsg( "Unable to parse workshop_localcache.txt into keyvalues.\n" );
	}
	KeyValues* maps = config->FindKey("maps");
	if ( !maps )
	{
		return;
	}
	KeyValues* save = TFInventoryManager()->GetSaveData();
	KeyValues* saveMaps = NULL;
	if ( save )
	{
		saveMaps = save->FindKey( "Maps" );
	}

	KeyValues* key = maps->GetFirstSubKey();
	while ( key )
	{
		bool isWorkshop = false;
		if ( key->GetInt("disabled") == 1 && !bShowDisabled )
		{
			mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
			key = key->GetNextKey();
			continue;
		}
		if ( m_iSelectedCategory == MapCategory_Favorites )
		{
			if ( maps && saveMaps && saveMaps->FindKey( key->GetName() ) )
			{
				KeyValues* pickupsSave = saveMaps->FindKey( key->GetName() );
				if ( pickupsSave->GetInt("Fav") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
			}
			else 
			{
				mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
				key = key->GetNextKey();
				continue;
			}
		}
		if ( !V_strnicmp( key->GetName(), "workshop_", 9 ) )
		{
			isWorkshop = true;
			if ( engine->GetAppID() != 440 && workshopConfig )
			{
				//char mapIDstr[MAX_PATH] = { 0 };
				//V_StrSlice( key->GetName(), 9, 0, mapIDstr, sizeof( mapIDstr ) );
				//PublishedFileId_t mapID = V_atoui64( mapIDstr );
				const char* mapKey = key->GetName() + 9;
				if ( !workshopConfig->FindKey( mapKey ) )
				{
					key = key->GetNextKey();
					continue;
				}
			}
		}
		KeyValues* tags = key->FindKey("tags");
		if ( tags )
		{
			if ( tags->GetInt("custom_hide") == 1 )
			{
				mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
				key = key->GetNextKey();
				continue;
			}
			switch ( m_iSelectedCategory )
			{
			case MapCategory_CP:
			{
				if ( tags->GetInt("cp_count") < 1 || tags->GetInt("ad") != 0 || tags->GetInt("ctf") != 0 || tags->GetInt("koth") != 0 || tags->GetInt("mvm") != 0 || tags->GetInt("vsh") != 0
					|| tags->GetInt("arena") != 0 || tags->GetInt("arena_pd") != 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_KOTH:
			{
				if ( tags->GetInt("koth") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_ARENA:
			{
				if ( ( tags->GetInt("arena") == 0 && tags->GetInt("arena_pd") == 0 ) || tags->GetInt("vsh") != 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_AD:
			{
				if ( tags->GetInt("ad") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_CTF:
			{
				if ( tags->GetInt("ctf") == 0 && tags->GetInt("rd") == 0 && tags->GetInt("sd") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_PL:
			{
				if ( tags->GetInt("pl") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_PLR:
			{
				if ( tags->GetInt("plr") == 0 && tags->GetInt("tow") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_MVM:
			{
				if ( tags->GetInt("mvm") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_PASS:
			{
				if ( tags->GetInt("pass") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_PD:
			{
				if ( tags->GetInt("pd") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_VSH:
			{
				if ( tags->GetInt("vsh") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_ZI:
			{
				if ( tags->GetInt("zi") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_Hallow:
			{
				if ( tags->GetInt("theme_hallow") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_Xmas:
			{
				if ( tags->GetInt("theme_xmas") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_TFSOLO:
			{
				if ( tags->GetInt("tfsolo") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_Workshop:
			{
				if ( !isWorkshop || tags->GetInt("workshop_tfsolo") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_Workshop_TF2:
			{
				if ( !isWorkshop || tags->GetInt("workshop_tfsolo") != 0 || tags->GetInt("workshop_tf2gr") != 0 || tags->GetInt("workshop_cf") != 0
					|| tags->GetInt("tf2c") != 0 || tags->GetInt("workshop_tf2c") != 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_Workshop_TF2GR:
			{
				if ( !isWorkshop || tags->GetInt("workshop_tf2gr") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_Workshop_CF:
			{
				if ( !isWorkshop || tags->GetInt("workshop_cf") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_TF2C:
			{
				if ( !isWorkshop || tags->GetInt("tf2c") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			case MapCategory_Workshop_TF2C:
			{
				if ( !isWorkshop || tags->GetInt("workshop_tf2c") == 0 )
				{
					mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
					key = key->GetNextKey();
					continue;
				}
				break;
			}
			default:
			{
				break;
			}
			}
		}
		else if ( m_iSelectedCategory != MapCategory_Default )
		{
			mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
			key = key->GetNextKey();
			continue;
		}

		const char* pszStateText = "*NEW*";
		int nMapState = MapState_Open;
		if ( saveMaps && saveMaps->FindKey( key->GetName() ) )
		{
			KeyValues* pickupsSave = saveMaps->FindKey( key->GetName() );
			if ( pickupsSave->GetInt( "Visits" ) != 0 )
			{
				pszStateText = ""; // "CLEAR"
			}
			nMapState = pickupsSave->GetInt( "State" );
			/*
			KeyValues* pickups = key->FindKey( "pickups" );
			if ( pickups )
			{
				int iPickups = 0;
				int iPickupsTotal = 0;
				KeyValues* pkey = pickups->GetFirstSubKey();
				while ( pkey )
				{
					iPickupsTotal++;
					if ( pickupsSave->GetInt( pkey->GetName() ) != 0)
					{
						iPickups++;
					}
					pkey = pkey->GetNextKey();
				}
				if ( iPickups != iPickupsTotal )
				{
					pszStateText = CFmtStr("%d/%d", iPickups, iPickupsTotal);
				}
			}
			*/
		}

		if ( nMapState == MapState_Hidden )
		{
			mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );
			key = key->GetNextKey();
			continue;
		}

		if ( m_wNameFilter.Count() != 0 )
		{
			if ( !DoesMapPassSearchFilter( key->GetName(), key->GetString("name"), m_wNameFilter.Base() ) )
			{
				key = key->GetNextKey();
				continue;
			}
		}

		CTFCustomMatchMapInfo info;
		info.m_MapFile = key->GetName();
		info.m_Name = key->GetString("name");
		info.m_ModeName = key->GetString("modename");
		info.m_ThumbArt = key->GetString("thumbArt");
		info.m_IsWorkshop = isWorkshop;
		info.m_IsUnsupported = false;
		info.m_StateText = V_strdup(pszStateText);
		info.m_MapState = nMapState;
		mapDupeCheck.AddToTail( V_strdup( key->GetName() ) );

		mapSort.AddToTail( info );
		key = key->GetNextKey();
	}

	if ( bShowUnsupported )
	{
		// Unsupported local maps
		FileFindHandle_t bspHandle;
		const char *pBspFileName = filesystem->FindFirstEx( "maps/*.bsp", "GAME", &bspHandle );
		while ( pBspFileName && pBspFileName[ 0 ] != '\0' )
		{
			if ( filesystem->FindIsDirectory( bspHandle ) )
			{
				pBspFileName = filesystem->FindNext( bspHandle );
				continue;
			}

			char szMapName[ 1024 ];
			V_strncpy( szMapName, pBspFileName, sizeof( szMapName ) );
			V_StripExtension( szMapName, szMapName, sizeof( szMapName ) );
			const char* MapName = V_strdup( szMapName );
			const char* MapDisplayName = V_strdup( GetUnsupportedMapDisplayName( MapName, false ) );

			if ( mapDupeCheck.Find( MapName ) != mapDupeCheck.InvalidIndex() )
			{
				pBspFileName = filesystem->FindNext( bspHandle );
				continue;
			}
			if ( !CheckUnsupportedMapName( MapName, m_iSelectedCategory ) )
			{
				pBspFileName = filesystem->FindNext( bspHandle );
				continue;
			}
			if ( m_wNameFilter.Count() != 0 )
			{
				if ( !DoesMapPassSearchFilter( MapDisplayName, MapName, m_wNameFilter.Base() ) )
				{
					pBspFileName = filesystem->FindNext( bspHandle );
					continue;
				}
			}

			CTFCustomMatchMapInfo info;
			info.m_MapFile = V_strdup( MapName );
			info.m_Name = V_strdup( MapDisplayName );
			info.m_ModeName = NULL;
			info.m_ThumbArt = NULL;
			info.m_IsWorkshop = false;
			info.m_IsUnsupported = true;
			info.m_StateText = V_strdup( "UNSUPPORTED" );
			info.m_MapState = MapState_Unsupported;
			mapSort.AddToTail( info );

			pBspFileName = filesystem->FindNext( bspHandle );
		}
		filesystem->FindClose( bspHandle );

		// Unsupported workshop maps
		KeyValues* wkey = workshopConfig->GetFirstSubKey();
		while ( wkey )
		{
			CFmtStr1024 fmtMapFile(
				"workshop_%s", wkey->GetName()
			);
			if ( mapDupeCheck.Find( fmtMapFile.Access() ) != mapDupeCheck.InvalidIndex() )
			{
				wkey = wkey->GetNextKey();
				continue;
			}

			char szMapName[ 1024 ];
			V_strncpy( szMapName, V_GetFileName( wkey->GetString() ), sizeof( szMapName ) );
			V_StripExtension( szMapName, szMapName, sizeof( szMapName ) );
			const char* MapName = V_strdup( szMapName );
			const char* MapDisplayName = V_strdup( GetUnsupportedMapDisplayName( MapName, false ) );
			if ( !CheckUnsupportedMapName( MapName, m_iSelectedCategory ) )
			{
				wkey = wkey->GetNextKey();
				continue;
			}

			if ( m_wNameFilter.Count() != 0 )
			{
				if ( !DoesMapPassSearchFilter( MapDisplayName, MapName, m_wNameFilter.Base() ) )
				{
					wkey = wkey->GetNextKey();
					continue;
				}
			}

			CTFCustomMatchMapInfo info;
			info.m_MapFile = V_strdup( fmtMapFile );
			info.m_Name = V_strdup( MapDisplayName );
			info.m_ModeName = NULL;
			info.m_ThumbArt = NULL;
			info.m_IsWorkshop = true;
			info.m_IsUnsupported = true;
			info.m_StateText = V_strdup( "UNSUPPORTED" );
			info.m_MapState = MapState_Unsupported;

			mapSort.AddToTail( info );
			wkey = wkey->GetNextKey();
		}
	}

	mapSort.Sort( TFCustomMatchMapSort );
	int column = (ScreenWidth() - 40) / 256;
	m_pListPanel->SetNumColumns( column );

	bool bFirstItem = false;
	int iItemCount = 0;

	FOR_EACH_VEC( mapSort, a )
	{
		iItemCount++;
		if ( iItemCount > 999 )
		{
			// too many items breaks the list panel
			break;
		}
		CTFCustomMatchMapInfo map = mapSort[a];

		EditablePanel* holder = new EditablePanel(objParent, "MapHolder");
		holder->SetSize(256, 192);

		ImagePanel* mapIcon = new ImagePanel(holder, "MapImage");
		if ( map.m_MapState == MapState_Locked || map.m_MapState == MapState_Mystery )
		{
			if ( map.m_IsWorkshop )
			{
				mapIcon->SetImage( "maps/menu_thumb_default_download" );
			}
			else
			{
				mapIcon->SetImage( "maps/menu_thumb_default" );
			}
		}
		else if ( map.m_ThumbArt && map.m_ThumbArt[0] )
		{
			mapIcon->SetImage( map.m_ThumbArt );
		}
		else
		{
			if ( map.m_IsWorkshop )
			{
				mapIcon->SetImage( "maps/menu_thumb_default_download" );
			}
			else
			{
				mapIcon->SetImage( "maps/menu_thumb_default" );
			}
		}
		mapIcon->SetSize(256, 256);
		mapIcon->SetZPos(5);
		mapIcon->SetShouldScaleImage(true);
		mapIcon->SetMouseInputEnabled(false);
		mapIcon->SetKeyBoardInputEnabled(false);

		CExLabel* label = new CExLabel(holder, "DescLabel", map.m_Name);
		label->SetContentAlignment(vgui::Label::a_south);
		label->SetTextInset(5, 0);
		label->SetFont(hTextFont);
		label->InvalidateLayout(true, true);
		label->SetFgColor(textColor);
		if ( map.m_MapState == MapState_Locked || map.m_MapState == MapState_Mystery )
		{
			label->SetText("???");
		}
		if ( map.m_MapState == MapState_Locked || map.m_MapState == MapState_LockedVisible )
		{
			label->SetFgColor(textRedColor);
		}
		label->SetZPos(10);
		label->SetSize(256, 192);
		label->SetMouseInputEnabled(false);
		label->SetKeyBoardInputEnabled(false);
		//label->SetWrap(true);

		CExLabel* labelShadow = new CExLabel(holder, "DescLabelShadow", map.m_Name);
		labelShadow->SetContentAlignment(vgui::Label::a_south);
		labelShadow->SetTextInset(8, 3);
		labelShadow->SetFont(hTextFont);
		labelShadow->InvalidateLayout(true, true);
		if ( map.m_MapState == MapState_Locked || map.m_MapState == MapState_Mystery )
		{
			label->SetText("???");
		}
		labelShadow->SetFgColor(textShadowColor);
		labelShadow->SetZPos(9);
		labelShadow->SetSize(256, 192);
		labelShadow->SetMouseInputEnabled(false);
		labelShadow->SetKeyBoardInputEnabled(false);
		//labelShadow->SetWrap(true);

		if ( map.m_StateText && map.m_StateText[0] )
		{
			CExLabel* label = new CExLabel(holder, "UnplayedLabel", map.m_StateText);
			label->SetContentAlignment(vgui::Label::a_northeast);
			label->SetTextInset(5, 0);
			label->SetFont(hTextFont);
			label->InvalidateLayout(true, true);
			if (FStrEq(map.m_StateText, "CLEAR"))
			{
				label->SetFgColor(textClearColor);
			}
			else
			{
				label->SetFgColor(textNewColor);
			}
			label->SetZPos(10);
			label->SetSize(256, 192);
			label->SetMouseInputEnabled(false);
			label->SetKeyBoardInputEnabled(false);

			CExLabel* labelShadow = new CExLabel(holder, "UnplayedLabelShadow", map.m_StateText);
			labelShadow->SetContentAlignment(vgui::Label::a_northeast);
			labelShadow->SetTextInset(8, 3);
			labelShadow->SetFont(hTextFont);
			labelShadow->InvalidateLayout(true, true);
			labelShadow->SetFgColor(textShadowColor);
			labelShadow->SetZPos(9);
			labelShadow->SetSize(256, 192);
			labelShadow->SetMouseInputEnabled(false);
			labelShadow->SetKeyBoardInputEnabled(false);
		}

		if ( map.m_MapState != MapState_Locked && map.m_MapState != MapState_LockedVisible )
		{
			CFmtStr1024 fmtMapCommand(
				"map$%s", map.m_MapFile
			);
			CExButton* mapButton = new CExButton(holder, "MapButton", "", this, fmtMapCommand);
			mapButton->SetSize(256, 192);
			mapButton->SetZPos(4);
			mapButton->AddActionSignalTarget(this);
			mapButton->SetVisible(true);
			if ( !bFirstItem )
			{
				mapButton->SetArmed(true);
				mapButton->RequestFocus(0);
				m_iszRequestedMap = V_strdup(map.m_MapFile);
				bFirstItem = true;
			}
		}

		m_pListPanel->AddItem(NULL, holder);
	}


}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMapDialog::DestroyControls()
{
	if ( m_pListPanel && m_pListPanel->GetItemCount() != 0 )
	{
		m_pListPanel->DeleteAllItems();
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFCustomMatchMapDialog::Deploy(void)
{
	SetVisible(true);
	MakePopup();
	MoveToFront();
	SetKeyBoardInputEnabled(true);
	SetMouseInputEnabled(true);
	TFModalStack()->PushModal(this);

	// Center it, keeping requested size
	int x, y, ww, wt, wide, tall;
	vgui::surface()->GetWorkspaceBounds(x, y, ww, wt);
	GetSize(wide, tall);
	SetPos(x + ((ww - wide) / 2), y + ((wt - tall) / 2));
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFAchievementsDialog::CTFAchievementsDialog(vgui::Panel* parent, bool bEmbed) : BaseClass(NULL, "TFAchievementsDialog")
{
	m_bEmbedded = bEmbed;

	// Need to use the clientscheme (we're not parented to a clientscheme'd panel)
	vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx(enginevgui->GetPanel(PANEL_CLIENTDLL), "resource/ClientScheme.res", "ClientScheme");
	SetScheme(scheme);
	SetProportional(true);

	m_pListPanel = new vgui::PanelListPanel(this, "PanelListPanel");

	m_pList = NULL;

	m_pToolTip = new CTFTextToolTip(this);
	m_pToolTipEmbeddedPanel = new vgui::EditablePanel(this, "TooltipPanel");
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled(false);
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled(false);
	m_pToolTip->SetEmbeddedPanel(m_pToolTipEmbeddedPanel);
	m_pToolTip->SetTooltipDelay(0);

	// 	MoveToCenterOfScreen();
	// 	SetSizeable( false );
	// 	SetDeleteSelfOnClose( true );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFAchievementsDialog::~CTFAchievementsDialog()
{
	
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAchievementsDialog::ApplySchemeSettings(vgui::IScheme* pScheme)
{
	BaseClass::ApplySchemeSettings(pScheme);

	if (m_bEmbedded)
	{
		LoadControlSettings("resource/ui/TFAchievementsDialog_Embedded.res");
	}
	else
	{
		LoadControlSettings("resource/ui/TFAchievementsDialog.res");
	}
	m_pListPanel->SetFirstColumnWidth(0);

	CreateControls();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAchievementsDialog::ApplySettings(KeyValues* inResourceData)
{
	BaseClass::ApplySettings(inResourceData);
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAchievementsDialog::OnClose()
{
	BaseClass::OnClose();

	TFModalStack()->PopModal(this);
	MarkForDeletion();
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *command - 
//-----------------------------------------------------------------------------
void CTFAchievementsDialog::OnCommand(const char* command)
{
	if ( !stricmp( command, "Ok" ) )
	{
		OnClose();
		return;
	}
	else if ( !stricmp( command, "Close" ) )
	{
		OnClose();
		return;
	}

	BaseClass::OnCommand(command);
}

void CTFAchievementsDialog::OnKeyCodeTyped(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (code == KEY_ESCAPE)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodeTyped(code);
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAchievementsDialog::OnKeyCodePressed(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if (GetBaseButtonCode(code) == KEY_XBUTTON_B || GetBaseButtonCode(code) == STEAMCONTROLLER_B || GetBaseButtonCode(code) == STEAMCONTROLLER_START)
	{
		OnClose();
	}
	else
	{
		BaseClass::OnKeyCodePressed(code);
	}
}


int TFAchievementsListSort( CBaseAchievement* const* p1, CBaseAchievement* const* p2 )
{
	if ( !(*p2)->IsAchieved() && (*p1)->IsAchieved() )
	{
		return 1;
	}
	else if ( (*p2)->IsAchieved() && !(*p1)->IsAchieved() )
	{
		return -1;
	}

	if ((*p2)->GetAchievementID() > (*p1)->GetAchievementID())
	{
		return -1;
	}

	return 1;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAchievementsDialog::CreateControls()
{
	DestroyControls();

	CAchievementMgr *pAchievementMgr = dynamic_cast<CAchievementMgr *>( engine->GetAchievementMgr() );
	if ( !pAchievementMgr )
		return;

	vgui::EditablePanel* pCtrl;

	Button* pButton;
	CheckButton* pBox;
	TextEntry* pEdit;
	ComboBox* pCombo;
	CCvarSlider* pSlider;
	CScriptListItem* pListItem;

	Panel* objParent = m_pListPanel;

	IScheme* pScheme = scheme()->GetIScheme(GetScheme());
	vgui::HFont hTextFont = pScheme->GetFont("HudFontSmallestBold", true);
	Color tanDark = pScheme->GetColor("TanDark", Color(255, 0, 0, 255));
	Color tfOrange = pScheme->GetColor("TFOrange", Color(145, 73, 59, 255));
	Color creditColor = Color(255, 255, 255, 255);

	CUtlVector<CBaseAchievement*> achSort;
	FOR_EACH_VEC(pAchievementMgr->m_vecAchievement, a)
	{
		achSort.AddToTail(pAchievementMgr->m_vecAchievement[a]);
	}
	achSort.Sort( TFAchievementsListSort );

	FOR_EACH_VEC( achSort, a )
	{
		CCustomAchievement *pAch = dynamic_cast<CCustomAchievement *>( achSort[a] );
		CFmtStr1024 fmtAchName(
			"#%s_NAME", pAch->GetName()
		);
		const wchar_t* nameLoc = g_pVGuiLocalize->Find( fmtAchName );
		wchar_t wszNumber1[16] = L"";
		wchar_t wszNumber2[16] = L"";
		wchar_t wszFmt[16] = L"%s1\n%s2/%s3";
		V_swprintf_safe(wszNumber1, L"%i", pAch->GetCount());
		V_swprintf_safe(wszNumber2, L"%i", pAch->GetGoal());
		wchar_t wszText[1024] = L"";
		g_pVGuiLocalize->ConstructString_safe( wszText, wszFmt, 3, nameLoc, wszNumber1, wszNumber2 );
		CFmtStr1024 fmtAchDesc(
			"#%s_DESC", pAch->GetName()
		);
		CFmtStr1024 fmtAchImage(
			"achievements/%s", pAch->GetName()
		);
		CFmtStr1024 fmtAchImageBW(
			"achievements/%s_bw", pAch->GetName()
		);

		Color targetColor = creditColor;
		if ( pAch->IsAchieved() )
		{
			targetColor = tanDark;
		}

		pCtrl = new vgui::EditablePanel(objParent, "AchHolder");
		pCtrl->InvalidateLayout( true, true );
		
		ImagePanel* achIcon = new vgui::ImagePanel( pCtrl, "AchImage" );
		if ( pAch->IsAchieved() )
		{
			if ( pAch->GetIcon() && pAch->GetIcon()[0] )
			{
				achIcon->SetImage( pAch->GetIcon() );
			}
			else
			{
				achIcon->SetImage( fmtAchImage );
			}
		}
		else
		{
			if ( pAch->GetIconBW() && pAch->GetIconBW()[0] )
			{
				achIcon->SetImage( pAch->GetIconBW() );
			}
			else
			{
				achIcon->SetImage( fmtAchImageBW );
			}
		}

		vgui::Label* pPrompt = new vgui::Label(pCtrl, "DescLabel", "");
		pPrompt->SetContentAlignment(vgui::Label::a_west);
		pPrompt->SetTextInset(90, 0);
		pPrompt->SetText(wszText);
		pPrompt->SetFont(hTextFont);
		pPrompt->InvalidateLayout(true, true);
		pPrompt->SetFgColor(targetColor);
		pPrompt->SetDisabledFgColor1(targetColor);
		pPrompt->SetDisabledFgColor2(targetColor);

		pPrompt->SetTooltip(m_pToolTip, fmtAchDesc);
		achIcon->SetTooltip( m_pToolTip, fmtAchDesc );

		pCtrl->SetSize( 450, 70 );
		achIcon->SetBounds( 0, 0, 64, 64 );
		pPrompt->SetBounds( 0, 0, 450, 70 );

		m_pListPanel->AddItem(NULL, pCtrl);
	}

}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAchievementsDialog::DestroyControls()
{
	m_pList = NULL;
	m_pListPanel->DeleteAllItems();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFAchievementsDialog::Deploy( void )
{
	SetVisible(true);
	MakePopup();
	MoveToFront();
	SetKeyBoardInputEnabled(true);
	SetMouseInputEnabled(true);
	TFModalStack()->PushModal(this);

	// Center it, keeping requested size
	int x, y, ww, wt, wide, tall;
	vgui::surface()->GetWorkspaceBounds(x, y, ww, wt);
	GetSize(wide, tall);
	SetPos(x + ((ww - wide) / 2), y + ((wt - tall) / 2));
}

//-----------------------------------------------------------------------------
// Purpose: Constructor
//-----------------------------------------------------------------------------
CTFOOBEDialog::CTFOOBEDialog( vgui::Panel* parent ) : BaseClass( NULL, "TFOOBEDialog" )
{
	// Need to use the clientscheme (we're not parented to a clientscheme'd panel)
	vgui::HScheme scheme = vgui::scheme()->LoadSchemeFromFileEx( enginevgui->GetPanel( PANEL_CLIENTDLL ), "resource/ClientScheme.res", "ClientScheme" );
	SetScheme( scheme );
	SetProportional( true );

	m_pListPanel = new vgui::PanelListPanel( this, "PanelListPanel" );

	m_pList = NULL;

	m_pToolTip = new CTFTextToolTip( this );
	m_pToolTipEmbeddedPanel = new vgui::EditablePanel( this, "TooltipPanel" );
	m_pToolTipEmbeddedPanel->SetKeyBoardInputEnabled( false );
	m_pToolTipEmbeddedPanel->SetMouseInputEnabled( false );
	m_pToolTip->SetEmbeddedPanel( m_pToolTipEmbeddedPanel );
	m_pToolTip->SetTooltipDelay( 0 );

	m_pDescription = new CInfoDescription();
	m_pDescription->InitFromFile( MOD_OOBE_FILE );
	//m_pDescription->TransferCurrentValues( NULL );
}

//-----------------------------------------------------------------------------
// Purpose: Destructor
//-----------------------------------------------------------------------------
CTFOOBEDialog::~CTFOOBEDialog()
{
	delete m_pDescription;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::ApplySchemeSettings( vgui::IScheme* pScheme )
{
	BaseClass::ApplySchemeSettings( pScheme );

	LoadControlSettings("resource/ui/TFOOBEDialog.res");
	m_pListPanel->SetFirstColumnWidth( 0 );

	CreateControls();
}


//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::ApplySettings( KeyValues* inResourceData )
{
	BaseClass::ApplySettings( inResourceData );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::OnClose()
{
	ApplyOOBE();

	BaseClass::OnClose();

	TFModalStack()->PopModal( this );
	MarkForDeletion();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::ApplyOOBE()
{
	ConVarRef tf_oobe_modern_controls( "tf_oobe_modern_controls" );
	if ( tf_oobe_modern_controls.GetBool() )
	{
		engine->ClientCmd_Unrestricted( "exec solo/oobe/modern_controls.cfg" );
	}
	else
	{
		engine->ClientCmd_Unrestricted( "exec solo/oobe/modern_controls_off.cfg" );
	}

	ConVarRef tf_oobe_modern_defaults( "tf_oobe_modern_defaults" );
	if ( tf_oobe_modern_defaults.GetBool() )
	{
		engine->ClientCmd_Unrestricted( "exec solo/oobe/modern_defaults.cfg" );
	}
	else
	{
		engine->ClientCmd_Unrestricted( "exec solo/oobe/modern_defaults_off.cfg" );
	}

	ConVarRef tf_oobe_multiplayer( "tf_oobe_multiplayer" );
	if ( !tf_oobe_multiplayer.GetBool() )
	{
		engine->ClientCmd_Unrestricted( "sv_use_steam_networking 0" );
		engine->ClientCmd_Unrestricted( "sv_lan 1" );
		engine->ClientCmd_Unrestricted( "tf_party_ignore_invites 1" );
		engine->ClientCmd_Unrestricted( "tf_party_join_request_mode 2" );
		engine->ClientCmd_Unrestricted( "sv_friends_only 1" );
		engine->ClientCmd_Unrestricted( "sv_allow_server_adverisement_to_master_server 0" );
	}
	else
	{
		engine->ClientCmd_Unrestricted( "sv_use_steam_networking 1" );
		engine->ClientCmd_Unrestricted( "sv_lan 0" );
		engine->ClientCmd_Unrestricted( "tf_party_ignore_invites 0" );
		engine->ClientCmd_Unrestricted( "tf_party_join_request_mode -1" );
		engine->ClientCmd_Unrestricted( "sv_friends_only 1" );
		engine->ClientCmd_Unrestricted( "sv_allow_server_adverisement_to_master_server 0" );
	}

	ConVarRef tf_oobe_viewed( "tf_oobe_viewed" );
	tf_oobe_viewed.SetValue( 1 );
	engine->ClientCmd_Unrestricted( "host_writeconfig" );
}

//-----------------------------------------------------------------------------
// Purpose: 
// Input  : *command - 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::OnCommand( const char* command )
{
	if ( !stricmp( command, "Ok" ) )
	{
		SaveValues();
		return;
	}
	else if ( !stricmp( command, "Close" ) )
	{
		SaveValues();
		return;
	}

	BaseClass::OnCommand( command );
}

void CTFOOBEDialog::OnKeyCodeTyped( KeyCode code )
{
	// force ourselves to be closed if the escape key it pressed
	if ( code == KEY_ESCAPE )
	{
		SaveValues();
	}
	else
	{
		BaseClass::OnKeyCodeTyped( code );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::OnKeyCodePressed(KeyCode code)
{
	// force ourselves to be closed if the escape key it pressed
	if ( GetBaseButtonCode( code ) == KEY_XBUTTON_B || GetBaseButtonCode( code ) == STEAMCONTROLLER_B || GetBaseButtonCode( code ) == STEAMCONTROLLER_START )
	{
		SaveValues();
	}
	else
	{
		BaseClass::OnKeyCodePressed( code );
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::OnDelayClose()
{
	OnClose();
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::CreateControls()
{
	DestroyControls();

	// Go through desciption creating controls
	CScriptObject* pObj;

	pObj = m_pDescription->pObjList;

	mpcontrol_t* pCtrl;

	vgui::Label* pCatLabel;
	Button* pButton;
	CheckButton* pBox;
	TextEntry* pEdit;
	ComboBox* pCombo;
	CCvarSlider* pSlider;
	CScriptListItem* pListItem;

	Panel* objParent = m_pListPanel;

	IScheme* pScheme = scheme()->GetIScheme(GetScheme());
	vgui::HFont hTextFont = pScheme->GetFont("HudFontSmallestBold", true);
	Color tanDark = pScheme->GetColor("TanDark", Color(255, 0, 0, 255));
	Color creditColor = Color(255, 255, 255, 255);

	while (pObj)
	{
		if (pObj->type == O_OBSOLETE)
		{
			pObj = pObj->pNext;
			continue;
		}

		pCtrl = new mpcontrol_t(objParent, "mpcontrol_t");
		pCtrl->type = pObj->type;

		// Force it to invalidate scheme now, so we can change color afterwards and have it persist
		pCtrl->InvalidateLayout(true, true);

		switch (pCtrl->type)
		{
		case O_BOOL:
			pBox = new CheckButton(pCtrl, "DescCheckButton", pObj->prompt);
			pBox->SetSelected(pObj->fdefValue != 0.0f ? true : false);

			pCtrl->pControl = (Panel*)pBox;
			pBox->SetFont(hTextFont);

			pBox->InvalidateLayout(true, true);

			pBox->SetFgColor(tanDark);
			pBox->SetDefaultColor(tanDark, pBox->GetBgColor());
			pBox->SetArmedColor(tanDark, pBox->GetBgColor());
			pBox->SetDepressedColor(tanDark, pBox->GetBgColor());
			pBox->SetSelectedColor(tanDark, pBox->GetBgColor());
			pBox->SetHighlightColor(tanDark);
			pBox->GetCheckImage()->SetColor(tanDark);
			break;
		case O_STRING:
		case O_NUMBER:
			pEdit = new TextEntry(pCtrl, "DescTextEntry");
			pEdit->InsertString(pObj->defValue);
			pCtrl->pControl = (Panel*)pEdit;
			pEdit->SetFont(hTextFont);

			pEdit->InvalidateLayout(true, true);
			pEdit->SetBgColor(Color(0, 0, 0, 255));
			break;
		case O_LIST:
		{
			pCombo = new ComboBox(pCtrl, "DescComboBox", 5, false);

			// track which row matches the current value
			int iRow = -1;
			int iCount = 0;
			pListItem = pObj->pListItems;
			while (pListItem)
			{
				if (iRow == -1 && !Q_stricmp(pListItem->szValue, pObj->curValue))
					iRow = iCount;

				pCombo->AddItem(pListItem->szItemText, NULL);
				pListItem = pListItem->pNext;
				++iCount;
			}


			pCombo->ActivateItemByRow(iRow);

			pCtrl->pControl = (Panel*)pCombo;
			pCombo->SetFont(hTextFont);
		}
		break;
		case O_SLIDER:
			pSlider = new CCvarSlider(pCtrl, "DescSlider", "Test", pObj->fMin, pObj->fMax, pObj->cvarname, false);
			pCtrl->pControl = (Panel*)pSlider;
			break;
		case O_BUTTON:
			pButton = new CExButton(pCtrl, "DescButton", pObj->prompt, this, pObj->defValue);
			pButton->SetFont(hTextFont);
			pCtrl->pControl = (Panel*)pButton;
			break;
		case O_CATEGORY:
			pCtrl->SetBorder(pScheme->GetBorder("OptionsCategoryBorder"));

			pCatLabel = new vgui::Label( pCtrl, "DescLabel", "" );
			pCatLabel->SetContentAlignment( vgui::Label::a_northwest );
			pCatLabel->SetTextInset(5, 0);
			pCatLabel->SetText( pObj->prompt );
			pCatLabel->SetFont( hTextFont );

			pCatLabel->SetWrap(true);
			pCatLabel->SetFont(pScheme->GetFont("HudFontSmallBold", true));
			pCatLabel->SetFgColor(pScheme->GetColor("TanLight", Color(255, 0, 0, 255)));

			pCatLabel->InvalidateLayout(true, true);
			pCtrl->pControl = (Panel*)pCatLabel;
			break;
		default:
			break;
		}

		if (pCtrl->type != O_BOOL && pCtrl->type != O_BUTTON && pCtrl->type != O_CATEGORY)
		{
			pCtrl->pPrompt = new vgui::Label(pCtrl, "DescLabel", "");
			pCtrl->pPrompt->SetContentAlignment(vgui::Label::a_west);
			pCtrl->pPrompt->SetTextInset(5, 0);
			pCtrl->pPrompt->SetText(pObj->prompt);
			pCtrl->pPrompt->SetFont(hTextFont);

			if (pCtrl->type == O_CATEGORY)
			{
				pCtrl->pPrompt->SetWrap(true);
				pCtrl->pPrompt->SetFont(pScheme->GetFont("HudFontSmallBold", true));
				pCtrl->pPrompt->SetFgColor(pScheme->GetColor("TanLight", Color(255, 0, 0, 255)));
			}
			else
			{
				pCtrl->pPrompt->SetFgColor(tanDark);
			}

			pCtrl->pPrompt->InvalidateLayout(true, true);
		}

		pCtrl->pScrObj = pObj;

		switch (pCtrl->type)
		{
		case O_BOOL:
		case O_STRING:
		case O_NUMBER:
		case O_LIST:
		case O_BUTTON:
			pCtrl->SetSize(m_iControlW, m_iControlH);
			break;
		case O_SLIDER:
			pCtrl->SetSize(m_iSliderW, m_iSliderH);
			break;
		case O_CATEGORY:
			int catwide, cattall;
			pCatLabel->GetContentSize(catwide, cattall);
			pCtrl->SetSize(m_iControlW, cattall / 10);
			break;
		default:
			break;
		}

		// Hook up the tooltip, if the entry has one
		if (pObj->tooltip && pObj->tooltip[0])
		{
			if (pCtrl->pPrompt)
			{
				pCtrl->pPrompt->SetTooltip(m_pToolTip, pObj->tooltip);
			}
			else
			{
				pCtrl->SetTooltip(m_pToolTip, pObj->tooltip);
				pCtrl->pControl->SetTooltip(m_pToolTip, pObj->tooltip);
			}
		}

		m_pListPanel->AddItem(NULL, pCtrl);

		// Link it in
		if (!m_pList)
		{
			m_pList = pCtrl;
			pCtrl->next = NULL;
		}
		else
		{
			mpcontrol_t* p;
			p = m_pList;
			while (p)
			{
				if (!p->next)
				{
					p->next = pCtrl;
					pCtrl->next = NULL;
					break;
				}
				p = p->next;
			}
		}

		pObj = pObj->pNext;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::DestroyControls()
{
	mpcontrol_t* p, * n;

	p = m_pList;
	while ( p )
	{
		n = p->next;
		//
		if ( p->pControl )
		{
			p->pControl->MarkForDeletion();
			p->pControl = NULL;
		}
		if ( p->pPrompt )
		{
			p->pPrompt->MarkForDeletion();
			p->pPrompt = NULL;
		}
		delete p;
		p = n;
	}

	m_pList = NULL;
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::Deploy( void )
{
	SetVisible( true );
	MakePopup();
	MoveToFront();
	SetKeyBoardInputEnabled( true );
	SetMouseInputEnabled( true );
	TFModalStack()->PushModal( this );

	// Center it, keeping requested size
	int x, y, ww, wt, wide, tall;
	vgui::surface()->GetWorkspaceBounds( x, y, ww, wt );
	GetSize( wide, tall );
	SetPos( x + ((ww - wide) / 2), y + ((wt - tall) / 2) );
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::GatherCurrentValues()
{
	if (!m_pDescription)
		return;

	// OK
	CheckButton* pBox;
	TextEntry* pEdit;
	ComboBox* pCombo;
	CCvarSlider* pSlider;

	mpcontrol_t* pList;

	CScriptObject* pObj;
	CScriptListItem* pItem;

	char szValue[256];
	char strValue[256];

	pList = m_pList;
	while (pList)
	{
		pObj = pList->pScrObj;

		if (pObj->type == O_CATEGORY || pObj->type == O_BUTTON)
		{
			pList = pList->next;
			continue;
		}

		if (!pList->pControl)
		{
			pObj->SetCurValue(pObj->defValue);
			pList = pList->next;
			continue;
		}

		switch (pObj->type)
		{
		case O_BOOL:
			pBox = (CheckButton*)pList->pControl;
			sprintf(szValue, "%s", pBox->IsSelected() ? "1" : "0");
			break;
		case O_NUMBER:
			pEdit = (TextEntry*)pList->pControl;
			pEdit->GetText(strValue, sizeof(strValue));
			sprintf(szValue, "%s", strValue);
			break;
		case O_STRING:
			pEdit = (TextEntry*)pList->pControl;
			pEdit->GetText(strValue, sizeof(strValue));
			sprintf(szValue, "%s", strValue);
			break;
		case O_LIST:
		{
			pCombo = (ComboBox*)pList->pControl;
			// pCombo->GetText( strValue, sizeof( strValue ) );
			int activeItem = pCombo->GetActiveItem();

			pItem = pObj->pListItems;
			//			int n = (int)pObj->fdefValue;

			while (pItem)
			{
				if (!activeItem--)
					break;

				pItem = pItem->pNext;
			}

			if (pItem)
			{
				sprintf(szValue, "%s", pItem->szValue);
			}
			else  // Couln't find index
			{
				//assert(!("Couldn't find string in list, using default value"));
				sprintf(szValue, "%s", pObj->defValue);
			}
			break;
		}
		case O_SLIDER:
			pSlider = (CCvarSlider*)pList->pControl;
			sprintf(szValue, "%.2f", pSlider->GetSliderValue());
			break;
		}

		// Remove double quotes and % characters
		UTIL_StripInvalidCharacters(szValue, sizeof(szValue));

		V_strcpy_safe(strValue, szValue);

		pObj->SetCurValue(strValue);

		pList = pList->next;
	}
}

//-----------------------------------------------------------------------------
// Purpose: 
//-----------------------------------------------------------------------------
void CTFOOBEDialog::SaveValues()
{
	GatherCurrentValues();

	if ( m_pDescription )
	{
		m_pDescription->WriteToConfig();
	}

	PostMessage( GetVPanel(), new KeyValues( "DelayClose" ), 0.1f );
}
