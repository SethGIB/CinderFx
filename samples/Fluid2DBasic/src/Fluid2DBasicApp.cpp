/*

Copyright (c) 2012-2013 Hai Nguyen
All rights reserved.

Distributed under the Boost Software License, Version 1.0.
http://www.boost.org/LICENSE_1_0.txt
http://www.geometrictools.com/License/Boost/LICENSE_1_0.txt

*/

#include "cinder/app/App.h"
#include "cinder/app/RendererGl.h"
#include "cinder/gl/gl.h"
#include "cinder/gl/GlslProg.h"
#include "cinder/gl/Texture.h"
#include "cinder/Utilities.h"
#include "cinder/CinderImGui.h"
#include "cinder/app/RendererGl.h"

using namespace ci;
using namespace ci::app;
using namespace std;

#include "cinderfx/Fluid2D.h"
using namespace cinderfx;

class Fluid2DBasicApp : public App {
public:
	void setup();
	void keyDown( ci::app::KeyEvent event );
	void mouseDown( ci::app::MouseEvent event );	
	void mouseDrag( ci::app::MouseEvent event );
	void touchesBegan( ci::app::TouchEvent event );
	void touchesMoved( ci::app::TouchEvent event );
	void touchesEnded( ci::app::TouchEvent event );
	void update();
	void draw();

private:
	float					mVelScale;
	float					mDenScale;
	ci::vec2				mPrevPos;
	cinderfx::Fluid2D		mFluid2D;
	ci::gl::Texture2dRef	mTex;
	vector<string>			mBoundaryLabels;
	int						mBoundaryId;

	void updateGUI();
};

void Fluid2DBasicApp::setup()
{
	glEnable( GL_TEXTURE_2D );
	
	mDenScale = 48;    
	
	mFluid2D.set( 216, 216 );
 	mFluid2D.setDensityDissipation( 0.99f );
	mVelScale = 3.0f*std::max( mFluid2D.resX(), mFluid2D.resY() );
	mBoundaryLabels.push_back( "None" );
	mBoundaryLabels.push_back( "Wall" );
	mBoundaryLabels.push_back( "Wrap" );
    
	mFluid2D.enableDensity();
	mFluid2D.enableVorticityConfinement();
	mFluid2D.initSimData();

	ImGui::Initialize();	
}

void Fluid2DBasicApp::keyDown( KeyEvent event )
{
	switch( event.getCode() ) {
	case KeyEvent::KEY_r:
		mFluid2D.initSimData();
		break;
	}
}

void Fluid2DBasicApp::mouseDown( MouseEvent event )
{
	mPrevPos = event.getPos();
}

void Fluid2DBasicApp::mouseDrag( MouseEvent event )
{
	float x = (event.getX()/(float)getWindowWidth())*mFluid2D.resX();
	float y = (event.getY()/(float)getWindowHeight())*mFluid2D.resY();	
	if( event.isLeftDown() ) {
		vec2 dv = vec2( event.getPos() ) - mPrevPos;
		mFluid2D.splatVelocity( x, y, mVelScale*dv );
		mFluid2D.splatDensity( x, y, mDenScale );
	}

	mPrevPos = event.getPos();
}

void Fluid2DBasicApp::touchesBegan( TouchEvent event )
{
}

void Fluid2DBasicApp::touchesMoved( TouchEvent event )
{
	const std::vector<TouchEvent::Touch>& touches = event.getTouches();
	for( std::vector<TouchEvent::Touch>::const_iterator cit = touches.begin(); cit != touches.end(); ++cit ) {
		vec2 prevPos = cit->getPrevPos();
		vec2 pos = cit->getPos();
		float x = (pos.x/(float)getWindowWidth())*mFluid2D.resX();
		float y = (pos.y/(float)getWindowHeight())*mFluid2D.resY();	
		vec2 dv = pos - prevPos;
		mFluid2D.splatVelocity( x, y, mVelScale*dv );
		mFluid2D.splatDensity( x, y, mDenScale );
	}
}

void Fluid2DBasicApp::touchesEnded( TouchEvent event )
{
}

void Fluid2DBasicApp::updateGUI()
{
	ImGui::Begin( "Fluid Params" );
	ImGui::Checkbox( "Stam Step", mFluid2D.stamStepAddr() );
	ImGui::Separator();
	ImGui::DragFloat( "Velocity Input Scale", &mVelScale, 1.0f, 0.0f, 10000.0f );
	ImGui::DragFloat( "Density Input Scale", &mDenScale, 1.0f, 0.0f, 1000.0f);
	ImGui::Separator();
	ImGui::DragFloat( "Velocity Dissipation", mFluid2D.velocityDissipationAddr(), 0.0001f, 0.0001f, 1.0f);
	ImGui::DragFloat( "Density Dissipation", mFluid2D.densityDissipationAddr(), 0.0001f, 0.0001f, 1.0f);
	ImGui::Separator();
	ImGui::DragFloat( "Velocity Viscosity", mFluid2D.velocityViscosityAddr(), 0.000001f, 0.000001f, 10.0f);
	ImGui::DragFloat( "Density Viscosity", mFluid2D.densityViscosityAddr(), 0.000001f, 0.000001f, 10.0f );
	ImGui::Separator();
	ImGui::Checkbox( "Vorticity Confinement", mFluid2D.enableVorticityConfinementAddr() );
	ImGui::Separator();
	ImGui::Combo( "Boundary Type", mFluid2D.boundaryTypeAddr(), mBoundaryLabels );
	ImGui::Separator();
	ImGui::Checkbox( "Enable Buoyancy", mFluid2D.enableBuoyancyAddr() );
	ImGui::DragFloat( "Buoyancy Scale", mFluid2D.buoyancyScaleAddr(), 0.001f, 0.0f, 100.0f);
	ImGui::DragFloat( "Vorticity Scale", mFluid2D.vorticityScaleAddr(), 0.001f, 1.0f, 100.0f );
	ImGui::End();
}

void Fluid2DBasicApp::update()
{
	mFluid2D.step();
	updateGUI();
	//
}

void Fluid2DBasicApp::draw()
{
	// clear out the window with black
	gl::clear( Color( 0, 0, 0 ) ); 

	Channel32f chan( mFluid2D.resX(), mFluid2D.resY(), mFluid2D.resX()*sizeof(float), 1, const_cast<float*>( mFluid2D.density().data() ) );

	if( ! mTex ) {
		mTex = gl::Texture::create( chan );
	} else {
		mTex->update( chan );
	}
	gl::color( Color( 1, 1, 1 ) );
	gl::draw( mTex, getWindowBounds() );
}

void prepareSettings( Fluid2DBasicApp::Settings *settings )
{
	settings->setWindowSize( 900, 900 );
    settings->setResizable( false ); 
	settings->setFrameRate( 240 );
	//settings->setMultiTouchEnabled();
}

CINDER_APP( Fluid2DBasicApp, RendererGl, prepareSettings )
