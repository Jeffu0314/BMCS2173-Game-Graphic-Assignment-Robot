#include <Windows.h>
#include <gl/GL.h>
#include <math.h>
#include <gl/GLU.h>
#include <iostream>

#define MY_PI 3.1415

#pragma comment (lib, "OpenGL32.lib")
#pragma comment (lib, "GLU32.lib")

#define WINDOW_TITLE "WASD,mouse control camera, I,J,K,L,U,O control light"

#pragma region Global Variable

//center circle
float centerX;
float centerY;
float radius;
int numSegment;

//RGB
float red = 1.0f;
float green = 1.0f;
float blue = 1.0f;

//rotate
float rotateX = 0.0f;
float rotateY = 0.0f;
float rotateZ = 0.0f;

float speed = 0.1f; //speed translate
float angle = 0.0f; //angle for rotate
float rotateSpeed = 3.0f; //speed rotate

float orbitAngle = 0.0f; //angle for orbit
float spinAngle = 0.0f;  //angle for self rotate

GLuint metalTexture = 0;
GLuint rustTexture = 0;
GLuint oldmetalTexture = 0;
GLuint blackmetalTexture = 0;
//pointer
GLUquadricObj* var = gluNewQuadric();

//light
GLfloat ambientLight[] = { 0.2f, 0.2f, 0.2f };
GLfloat diffuseLight[] = { 1.0f, 1.0f, 1.0f };
GLfloat diffuseLight1Position[] = { 0.0f, 1.2f, -1.0f };
GLfloat diffuseLight2Position[] = { 0.0f, 0.0f, 0.0f };

GLfloat redColor[] = { 1.0f, 0.0f, 0.0f };
GLfloat greenColor[] = { 0.0f, 1.0f, 0.0f };
GLfloat blueColor[] = { 0.0f, 0.0f, 1.0f };
GLfloat whiteColor[] = { 1.0f, 1.0f, 1.0f };
GLfloat blackColor[] = { 0.0f, 0.0f, 0.0f };
GLfloat grayColor[] = { 0.5f, 0.5f, 0.5f };

bool lightOn = true;
float lightAngle = 0.0f;

//shadow
// shadow 1
GLfloat shadowDiffuseColor[] = { 0.0f, 0.0f, 0.0f };
GLfloat shadowAmbienColor[] = { 0.0f, 0.0f, 0.0f };

// shadow 2
GLfloat shadowDiffuseColor2[] = { 0.0f, 0.0f, 0.0f };
GLfloat shadowAmbienColor2[] = { 1.0f, 0.0f, 0.0f };

GLfloat shadowMatrix1[16] = {};
GLfloat shadowMatrix2[16] = {};

//camara
float cameraAngleX = 0.0f; // 绕X轴旋转（上下看）
float cameraAngleY = 0.0f; // 绕Y轴旋转（左右看）
float cameraAngleZ = 0.0f;
int lastMouseX, lastMouseY; // 记录上一次鼠标位置
bool isDragging = false;    // 记录鼠标左键是否按下

float playerX = 0.0f;
float playerY = -5.0f;
float playerZ = -25.0f;

float moveSpeed = 0.5f;

int cameraMode = 0;

#pragma endregion

#pragma region Animation Variable
//leg
float leftThighX = 0.0f;
float leftThighY = 0.0f;
float rightThighX = 0.0f;
float rightThighY = 0.0f;

float leftKneeAngle = 0.0f;
float rightKneeAngle = 0.0f;

//arm
float leftShoulderY = 0.0f;
float leftShoulderX = 0.0f;
float rightShoulderY = 0.0f;
float rightShoulderX = 0.0f;

float leftElbowAngle = 0.0f;
float rightElbowAngle = 0.0f;

float leftWristX = 0.0f;
float leftWristY = 0.0f;
float rightWristX = 0.0f;
float rightWristY = 0.0f;

//head
float headXoffset = 0.0f;
float headYoffset = 0.0f;

//body
float bodyYoffset = 0.0f;
float bodyXoffset = 0.0f;

//waist
float waistXoffset = 0.0f;
float waistYoffset = 0.0f;

float leftWaistArmor = 0.0f;
float rightWaistArmor = 0.0f;

float deltaTime = 0.016f;

//animation 
bool isWalking = false;
float walkTime = 0.0f;
float walkSpeed = 3.0f;
float walkAngle = 45.0f;

bool isAttacking = false;
float attackTime = 0.0f;
float attackDuration = 3.0f;

bool isGuarding = false;
float guardTime = 0.0f;
float guardDuration = 3.0f;

int currentTextureID = 0;

#pragma endregion

struct Vec3 {
	float x, y, z;
};

Vec3 Normalize(const Vec3& v)
{
	float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
	return { v.x / len, v.y / len, v.z / len };
}

Vec3 Cross(const Vec3& a, const Vec3& b)
{
	return {
		a.y * b.z - a.z * b.y,
		a.z * b.x - a.x * b.z,
		a.x * b.y - a.y * b.x
	};
}

Vec3 CalcNormal(const Vec3& p1, const Vec3& p2, const Vec3& p3)
{
	Vec3 v1 = { p2.x - p1.x, p2.y - p1.y, p2.z - p1.z };
	Vec3 v2 = { p3.x - p1.x, p3.y - p1.y, p3.z - p1.z };

	Vec3 n = Cross(v1, v2);
	return Normalize(n);
}

void LoadTexture(LPCSTR filename, GLuint& texID) {
	if (texID != 0) return;

	HBITMAP hBMP = (HBITMAP)LoadImage(GetModuleHandle(NULL),
		filename, IMAGE_BITMAP, 0, 0,
		LR_CREATEDIBSECTION | LR_LOADFROMFILE);
	if (!hBMP) {
		std::cout << "Failed to load texture: " << filename << std::endl;
		return;
	}

	BITMAP bmp;
	GetObject(hBMP, sizeof(BITMAP), &bmp);

	glGenTextures(1, &texID);
	glBindTexture(GL_TEXTURE_2D, texID);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	// optionally set wrapping
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, bmp.bmWidth, bmp.bmHeight,
		0, GL_BGR_EXT, GL_UNSIGNED_BYTE, bmp.bmBits);

	DeleteObject(hBMP);
}

void textureSetup() {

	LoadTexture("texture/metal.bmp", metalTexture);
	LoadTexture("texture/rust.bmp", rustTexture);
	LoadTexture("texture/oldmetal.bmp", oldmetalTexture);
	LoadTexture("texture/blackmetal.bmp", blackmetalTexture);
}

void deleteTexture() {

	glDeleteTextures(1, &metalTexture);
	glDeleteTextures(1, &rustTexture);
	glDeleteTextures(1, &oldmetalTexture);
	glDeleteTextures(1, &blackmetalTexture);

}

void SetMaterial(float r, float g, float b) {
	GLfloat ambient[] = { r * 0.2f, g * 0.2f, b * 0.2f, 1.0f };
	GLfloat diffuse[] = { r, g, b, 1.0f };
	GLfloat specular[] = { 0.3f, 0.3f, 0.3f, 1.0f };
	GLfloat matShininess = 32.0f;

	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
	glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, matShininess);
}

void ResetPose()
{
	//leg
	leftThighX = rightThighX = 0;
	leftThighY = rightThighY = 0;
	leftKneeAngle = rightKneeAngle = 0;

	//hand
	leftShoulderX = rightShoulderX = 0;
	leftShoulderY = rightShoulderY = 0;
	leftElbowAngle = rightElbowAngle = 0;

	leftWristX = rightWristX = 0.0f;
	rightWristY = leftWristY = 0.0f;

	//head
	headXoffset = 0.0f;
	headYoffset = 0.0f;

	//body
	bodyYoffset = 0.0f;
	bodyXoffset = 0.0f;

	//waist
	waistXoffset = 0.0f;
	waistYoffset = 0.0f;
	leftWaistArmor = 0.0f;
	rightWaistArmor = 0.0f;
}

void UpdateWalk(float dt) {
	if (!isWalking)
	{
		//back standing
		leftThighX = rightThighX = 0.0f;
		leftKneeAngle = rightKneeAngle = 0.0f;

		leftShoulderX = rightShoulderX = 0.0f;
		leftElbowAngle = rightElbowAngle = 0.0f;
		return;
	}

	walkTime += dt * walkSpeed;
	float s = sin(walkTime);

	//head 
	headYoffset = max(-15.0f, s) * 15.0f;

	//legs
	leftThighX = s * walkAngle;
	rightThighX = -s * walkAngle;

	
	rightWaistArmor = -max(0.0f, -s) * walkAngle;
	
	leftWaistArmor = -max(0.0f, s) * walkAngle;

	leftKneeAngle = max(0.0f, s * 30.0f);
	rightKneeAngle = max(0.0f, -s * 30.0f);

	//arms
	float armSwing = walkAngle * 0.6f;

	leftShoulderX = s * armSwing;
	rightShoulderX = -s * armSwing;

	leftElbowAngle = leftShoulderX * 1.5f;
	rightElbowAngle = rightShoulderX * 1.5f;
}

void UpdateAttack(float dt)
{
	attackTime += dt;
	float t = attackTime / attackDuration;

	if (t >= 1.0f)
	{
		isAttacking = false;
		ResetPose();
		return;
	}

	//攻击曲线
	float swing = sin(t * MY_PI);   // 0 → 1 → 0

	// 右肩：横砍
	rightShoulderX = -90.0f * swing;

	// 右肘：略弯
	rightElbowAngle = -25.0f * swing;

	rightWristY = 30.0f * swing;

	// 左肘：略弯
	leftElbowAngle = -45.0f * swing;

	// 身体扭转
	bodyYoffset = 60.0f * swing;

	// 头
	headYoffset = -15.0f * swing;

	// 腰部；扭转
	waistYoffset = 25.0f * swing;

	// 身体扭转
	bodyYoffset = 60.0f * swing;

	rightThighX = -90 * swing;

	leftWaistArmor = -90 * swing;

	leftThighX = 30 * swing;

	rightKneeAngle = 90 * swing;

	
}

void UpdateGuard(float dt) {
	guardTime += dt;
	float t = guardTime / guardDuration;

	if (t >= 1.0f)
	{
		isGuarding = false;
		ResetPose();
		return;
	}

	// 防御
	float swing = sin(t * MY_PI);   // 0 → 1 → 0

	// 左肩：举起
	leftShoulderX = -90.0f * swing;

	// 左肘：略弯
	leftElbowAngle = -45.0f * swing;

	// 右走
	rightElbowAngle = -30.0f * swing;

	// 头
	headYoffset = 15.0f * swing;

	// 腰部；扭转
	waistYoffset = 25.0f * swing;

	// 身体扭转
	bodyYoffset = -60.0f * swing;

	leftThighX = -90 * swing;

	rightWaistArmor = -90 * swing;

	rightThighX = 30 * swing;

	leftKneeAngle = 90 * swing;

	waistXoffset = 20 * swing;
}

void UpdateAnimation(float dt)
{
	if (isAttacking)
	{
		UpdateAttack(dt);
		return;
	}
	if (isGuarding) {
		UpdateGuard(dt);
		return;
	}

	if (isWalking)
		UpdateWalk(dt);
}


LRESULT WINAPI WindowProcedure(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_DESTROY:
		PostQuitMessage(0);
		break;


	case WM_LBUTTONDOWN:
		isDragging = true;
		lastMouseX = LOWORD(lParam);
		lastMouseY = HIWORD(lParam);

		SetCapture(hWnd);
		break;

		// --- 鼠标抬起：停止记录 ---
	case WM_LBUTTONUP:
		isDragging = false;
		ReleaseCapture();
		break;

		// --- 鼠标移动：计算旋转角度 ---
	case WM_MOUSEMOVE:
		if (isDragging) {
			int x = LOWORD(lParam);
			int y = HIWORD(lParam);

			// limit angle to avoid camera rotate over
			if (cameraAngleX > 89.0f) cameraAngleX = 89.0f;
			if (cameraAngleX < -89.0f) cameraAngleX = -89.0f;

			// 更新 Y 轴旋转（水平移动鼠标，机体绕 Y 轴转）
			cameraAngleY += (x - lastMouseX) * 0.2f;
			// 更新 X 轴旋转（垂直移动鼠标，机体绕 X 轴转）
			cameraAngleX += (y - lastMouseY) * 0.2f;


			lastMouseX = x;
			lastMouseY = y;
		}
		break;

	case WM_KEYDOWN:

		float radY = cameraAngleY * (MY_PI / 180.0f);
		float radX = cameraAngleX * (MY_PI / 180.0f);

		switch (wParam)
		{
			//camera move
		case 'W': // 核心修改：看向哪走哪
			// X 轴位移：受左右转影响，也受上下看的影响（投影）
			playerX += sin(radY) * cos(radX) * moveSpeed;
			// Y 轴位移：只受上下看影响
			// 注意：cameraAngleX 为正通常是往下看，所以这里用 -= 
			playerY += sin(radX) * moveSpeed;
			// Z 轴位移
			playerZ += cos(radY) * cos(radX) * moveSpeed;
			break;
		case 'S': // 后退
			playerX -= sin(radY) * cos(radX) * moveSpeed;
			playerY += sin(radX) * moveSpeed;
			playerZ -= cos(radY) * cos(radX) * moveSpeed;
			break;
		case 'A': // 左平移（保持在水平面平移，通常不需要上下高度变化）
			playerX += sin(radY - MY_PI / 2) * moveSpeed;
			playerZ += cos(radY - MY_PI / 2) * moveSpeed;
			break;
		case 'D': // 右平移
			playerX += sin(radY + MY_PI / 2) * moveSpeed;
			playerZ += cos(radY + MY_PI / 2) * moveSpeed;
			break;

			//Light movement
		case 'I':
			diffuseLight1Position[1] += speed;
			break;
		case 'K':
			diffuseLight1Position[1] -= speed;
			break;
		case 'J':
			diffuseLight1Position[0] -= speed;
			break;
		case 'L':
			diffuseLight1Position[0] += speed;
			break;
		case 'O':
			diffuseLight1Position[2] += speed;
			break;
		case 'U':
			diffuseLight1Position[2] -= speed;
			break;

		case '1':
			isWalking = !isWalking;
			break;
		case '2':
			if (!isAttacking) {
				isAttacking = true;
				attackTime = 0.0f;
			}
			break;
		case '3':
			if (!isGuarding) {
				isGuarding = true;
				guardTime = 0.0f;
			}
			break;

			//change cam mode
		case 'F':
			cameraMode = 0;//Frustum
			break;
		case 'G':
			cameraMode = 1;//Perspective
			break;
		case 'H':
			cameraMode = 2;//Ortho
			break;

		case 'B'://switch on/off light
			lightOn = !lightOn;
			break;

		case '6':
			currentTextureID = 6; // 切换到 blackmetakTexture
			break;
		case '7':
			currentTextureID = 7; // 切换到 metalTexture
			break;
		case '8':
			currentTextureID = 8; // 切换到 rustTexture
			break;
		case '9':
			currentTextureID = 9; // 切换到 oldmetalTexture
			break;
		case '0':
			currentTextureID = 0; // 关闭贴图
			break;

		case VK_ESCAPE:
			PostQuitMessage(0);
			break;
		case VK_SPACE://reset all
			playerX = 0.0f;
			playerY = -5.0f;
			playerZ = -25.0f;
			currentTextureID = 0;
			isWalking = false;
			isAttacking = false;
			isGuarding = false;
			ResetPose();
			break;
		default:
			break;
		}
		/*if (wParam == VK_ESCAPE) PostQuitMessage(0);
		break;*/
	}



	return DefWindowProc(hWnd, msg, wParam, lParam);
}
//--------------------------------------------------------------------

bool InitPixelFormat(HDC hdc)
{
	PIXELFORMATDESCRIPTOR pfd;
	ZeroMemory(&pfd, sizeof(PIXELFORMATDESCRIPTOR));

	pfd.cAlphaBits = 8;
	pfd.cColorBits = 32;
	pfd.cDepthBits = 24;
	pfd.cStencilBits = 0;

	pfd.dwFlags = PFD_DOUBLEBUFFER | PFD_SUPPORT_OPENGL | PFD_DRAW_TO_WINDOW;

	pfd.iLayerType = PFD_MAIN_PLANE;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.nSize = sizeof(PIXELFORMATDESCRIPTOR);
	pfd.nVersion = 1;

	// choose pixel format returns the number most similar pixel format available
	int n = ChoosePixelFormat(hdc, &pfd);

	// set pixel format returns whether it sucessfully set the pixel format
	if (SetPixelFormat(hdc, n, &pfd))
	{
		return true;
	}
	else
	{
		return false;
	}
}
//--------------------------------------------------------------------

//draw function
void DrawCube(float w, float h, float d, float tx, float ty, float tz,
	float rx, float ry, float rz, float r, float g, float b, GLuint texture = 0)
{
	float x1 = 0, y1 = 0, z1 = 0;
	float x2 = w, y2 = h, z2 = d;

	glPushMatrix();
	glTranslatef(tx, ty, tz);
	glRotatef(rx, 1, 0, 0);
	glRotatef(ry, 0, 1, 0);
	glRotatef(rz, 0, 0, 1);
	glColor3f(r, g, b);

	SetMaterial(r, g, b);


	switch (currentTextureID)
	{
	case 6:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, blackmetalTexture); // 对应 6
		break;
	case 7:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, metalTexture); // 对应 7
		break;
	case 8:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, rustTexture); // 对应 8
		break;
	case 9:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, oldmetalTexture); // 对应 9
		break;
	default:
		glDisable(GL_TEXTURE_2D);
		break;
	}


	glBegin(GL_QUADS);

	// FRONT +z
	glNormal3f(0, 0, 1);
	glTexCoord2f(0, 0); glVertex3f(x1, y1, z2);
	glTexCoord2f(1, 0); glVertex3f(x2, y1, z2);
	glTexCoord2f(1, 1); glVertex3f(x2, y2, z2);
	glTexCoord2f(0, 1); glVertex3f(x1, y2, z2);

	// BACK -z
	glNormal3f(0, 0, -1);
	glTexCoord2f(1, 0); glVertex3f(x1, y1, z1);
	glTexCoord2f(0, 0); glVertex3f(x2, y1, z1);
	glTexCoord2f(0, 1); glVertex3f(x2, y2, z1);
	glTexCoord2f(1, 1); glVertex3f(x1, y2, z1);

	// LEFT -x
	glNormal3f(-1, 0, 0);
	glTexCoord2f(0, 0); glVertex3f(x1, y1, z1);
	glTexCoord2f(1, 0); glVertex3f(x1, y1, z2);
	glTexCoord2f(1, 1); glVertex3f(x1, y2, z2);
	glTexCoord2f(0, 1); glVertex3f(x1, y2, z1);

	// RIGHT +x
	glNormal3f(1, 0, 0);
	glTexCoord2f(0, 0); glVertex3f(x2, y1, z2);
	glTexCoord2f(1, 0); glVertex3f(x2, y1, z1);
	glTexCoord2f(1, 1); glVertex3f(x2, y2, z1);
	glTexCoord2f(0, 1); glVertex3f(x2, y2, z2);

	// TOP +y
	glNormal3f(0, 1, 0);
	glTexCoord2f(0, 1); glVertex3f(x1, y2, z2);
	glTexCoord2f(1, 1); glVertex3f(x2, y2, z2);
	glTexCoord2f(1, 0); glVertex3f(x2, y2, z1);
	glTexCoord2f(0, 0); glVertex3f(x1, y2, z1);

	// BOTTOM -y
	glNormal3f(0, -1, 0);
	glTexCoord2f(1, 1); glVertex3f(x1, y1, z1);
	glTexCoord2f(0, 1); glVertex3f(x2, y1, z1);
	glTexCoord2f(0, 0); glVertex3f(x2, y1, z2);
	glTexCoord2f(1, 0); glVertex3f(x1, y1, z2);

	glEnd();

	glPopMatrix();
	glBindTexture(GL_TEXTURE_2D, 0);

}

void DrawCylinder(float radius, float height, float tx, float ty, float tz,
	float rx, float ry, float rz, float r, float g, float b, GLuint texture = 0)
{
	glPushMatrix();
	glTranslatef(tx, ty, tz);
	glRotatef(rx, 1, 0, 0);
	glRotatef(ry, 0, 1, 0);
	glRotatef(rz, 0, 0, 1);
	glColor3f(r, g, b);

	switch (currentTextureID)
	{
	case 6:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, blackmetalTexture); // 对应 6
		break;
	case 7:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, metalTexture); // 对应 7
		break;
	case 8:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, rustTexture); // 对应 8
		break;
	case 9:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, oldmetalTexture); // 对应 9
		break;
	default:
		// 如果传入的不是 7, 8, 9，则不使用贴图
		glDisable(GL_TEXTURE_2D);
		break;
	}

	GLfloat matColor[] = { r, g, b, 1.0f };
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, matColor);
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, matColor);

	GLUquadric* quad = gluNewQuadric();
	gluQuadricNormals(quad, GLU_SMOOTH);

	// Cylinder side
	gluCylinder(quad, radius, radius, height, 32, 32);

	// Top cap
	glPushMatrix();
	glTranslatef(0, 0, height);
	glNormal3f(0, 0, 1);
	gluDisk(quad, 0, radius, 32, 1);
	glPopMatrix();

	// Bottom cap
	glNormal3f(0, 0, -1);
	gluDisk(quad, 0, radius, 32, 1);

	gluDeleteQuadric(quad);

	glPopMatrix();

	glBindTexture(GL_TEXTURE_2D, 0);
}

void DrawCon(float baseRadius, float topRadius, float height, GLuint slice, GLuint stack,
	float tx, float ty, float tz, float rx, float ry, float rz, float r, float g, float b, GLuint texture = 0)
{
	glPushMatrix();
	glTranslatef(tx, ty, tz);
	glRotatef(rx, 1, 0, 0);
	glRotatef(ry, 0, 1, 0);
	glRotatef(rz, 0, 0, 1);
	glColor3f(r, g, b);

	switch (currentTextureID)
	{
	case 6:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, blackmetalTexture); // 对应 6
		break;
	case 7:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, metalTexture); // 对应 7
		break;
	case 8:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, rustTexture); // 对应 8
		break;
	case 9:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, oldmetalTexture); // 对应 9
		break;
	default:
		// 如果传入的不是 7, 8, 9，则不使用贴图
		glDisable(GL_TEXTURE_2D);
		break;
	}
	if (texture == 0) {
		glDisable(GL_TEXTURE_2D);
	}

	GLfloat matColor[] = { r, g, b, 1.0f };
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, matColor);
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, matColor);

	GLUquadric* quad = gluNewQuadric();
	gluQuadricNormals(quad, GLU_SMOOTH);

	// Cylinder side
	gluCylinder(quad, baseRadius, topRadius, height, slice, stack);

	glPopMatrix();

	glBindTexture(GL_TEXTURE_2D, 0);
}

void DrawSphere(float radius, float tx, float ty, float tz,
	float rx, float ry, float rz, float r, float g, float b, GLuint texture = 0)
{
	glPushMatrix();
	glTranslatef(tx, ty, tz);
	glRotatef(rx, 1, 0, 0);
	glRotatef(ry, 0, 1, 0);
	glRotatef(rz, 0, 0, 1);

	glColor3f(r, g, b);

	SetMaterial(r, g, b);

	switch (currentTextureID)
	{
	case 6:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, blackmetalTexture); // 对应 6
		break;
	case 7:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, metalTexture); // 对应 7
		break;
	case 8:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, rustTexture); // 对应 8
		break;
	case 9:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, oldmetalTexture); // 对应 9
		break;
	default:
		// 如果传入的不是 7, 8, 9，则不使用贴图
		glDisable(GL_TEXTURE_2D);
		break;
	}

	GLfloat matColor[] = { r, g, b, 1.0f };
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, matColor);
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, matColor);

	GLUquadric* quad = gluNewQuadric();
	gluQuadricNormals(quad, GLU_SMOOTH);
	gluQuadricTexture(quad, GL_TRUE);
	gluSphere(quad, radius, 32, 32);

	gluDeleteQuadric(quad);

	glPopMatrix();
	glBindTexture(GL_TEXTURE_2D, 0);
}

void DrawPyramid(float size, float height, float tx, float ty, float tz,
	float rx, float ry, float rz, float r, float g, float b, GLuint texture = 0)
{
	float half = size * 0.5f;

	Vec3 top = { 0.0f, height, 0.0f };
	Vec3 v1 = { -half, 0.0f,  half };
	Vec3 v2 = { half, 0.0f,  half };
	Vec3 v3 = { half, 0.0f, -half };
	Vec3 v4 = { -half, 0.0f, -half };

	glPushMatrix();
	glTranslatef(tx, ty, tz);
	glRotatef(rx, 1, 0, 0);
	glRotatef(ry, 0, 1, 0);
	glRotatef(rz, 0, 0, 1);
	glColor3f(r, g, b);

	switch (currentTextureID)
	{
	case 6:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, blackmetalTexture); // 对应 6
		break;
	case 7:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, metalTexture); // 对应 7
		break;
	case 8:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, rustTexture); // 对应 8
		break;
	case 9:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, oldmetalTexture); // 对应 9
		break;
	default:
		// 如果传入的不是 7, 8, 9，则不使用贴图
		glDisable(GL_TEXTURE_2D);
		break;
	}

	// 2. 颜色重置：如果不重置为白色，纹理会与传入的 r,g,b 混合导致变色
	glColor3f(1.0f, 1.0f, 1.0f);

	// 3. 材质设置（如果你开启了灯光，这很重要）
	GLfloat matColor[] = { r, g, b, 1.0f };
	glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, matColor);
	glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, matColor);

	// --- 4个三角形侧面 ---
	glBegin(GL_TRIANGLES);

	// Front 
	Vec3 n1 = CalcNormal(top, v1, v2);
	glNormal3f(n1.x, n1.y, n1.z);
	glTexCoord2f(0.5f, 1.0f); glVertex3f(top.x, top.y, top.z);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(v1.x, v1.y, v1.z);
	glTexCoord2f(1.0f, 0.0f); glVertex3f(v2.x, v2.y, v2.z);

	// Right Face
	Vec3 n2 = CalcNormal(top, v2, v3);
	glNormal3f(n2.x, n2.y, n2.z);
	glTexCoord2f(0.5f, 1.0f); glVertex3f(top.x, top.y, top.z);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(v2.x, v2.y, v2.z);
	glTexCoord2f(1.0f, 0.0f); glVertex3f(v3.x, v3.y, v3.z);

	// Back Face
	Vec3 n3 = CalcNormal(top, v3, v4);
	glNormal3f(n3.x, n3.y, n3.z);
	glTexCoord2f(0.5f, 1.0f); glVertex3f(top.x, top.y, top.z);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(v3.x, v3.y, v3.z);
	glTexCoord2f(1.0f, 0.0f); glVertex3f(v4.x, v4.y, v4.z);

	// Left Face
	Vec3 n4 = CalcNormal(top, v4, v1);
	glNormal3f(n4.x, n4.y, n4.z);
	glTexCoord2f(0.5f, 1.0f); glVertex3f(top.x, top.y, top.z);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(v4.x, v4.y, v4.z);
	glTexCoord2f(1.0f, 0.0f); glVertex3f(v1.x, v1.y, v1.z);
	glEnd();

	// --- 底部正方形 ---
	glBegin(GL_QUADS);

	glNormal3f(0.0f, -1.0f, 0.0f);
	glTexCoord2f(0.0f, 1.0f); glVertex3f(v1.x, v1.y, v1.z);
	glTexCoord2f(1.0f, 1.0f); glVertex3f(v2.x, v2.y, v2.z);
	glTexCoord2f(1.0f, 0.0f); glVertex3f(v3.x, v3.y, v3.z);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(v4.x, v4.y, v4.z);
	glEnd();

	glPopMatrix();
	glBindTexture(GL_TEXTURE_2D, 0);
}

//5
void DrawTriPrism(float size, float height, float depth, float tx, float ty, float tz,
	float rx, float ry, float rz, float r, float g, float b, GLuint texture = 0)
{
	// -------- vertices --------
	Vec3 f1 = { -size / 2, 0.0f,  depth / 2 };
	Vec3 f2 = { size / 2, 0.0f,  depth / 2 };
	Vec3 f3 = { 0.0f,     height, depth / 2 };

	Vec3 b1 = { -size / 2, 0.0f, -depth / 2 };
	Vec3 b2 = { size / 2, 0.0f, -depth / 2 };
	Vec3 b3 = { 0.0f,     height,-depth / 2 };

	glPushMatrix();
	glTranslatef(tx, ty, tz);
	glRotatef(rx, 1, 0, 0);
	glRotatef(ry, 0, 1, 0);
	glRotatef(rz, 0, 0, 1);
	glColor3f(r, g, b);

	//material
	SetMaterial(r, g, b);

	switch (currentTextureID)
	{
	case 6:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, blackmetalTexture); // 对应 6
		break;
	case 7:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, metalTexture); // 对应 7
		break;
	case 8:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, rustTexture); // 对应 8
		break;
	case 9:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, oldmetalTexture); // 对应 9
		break;
	default:
		// 如果传入的不是 7, 8, 9，则不使用贴图
		glDisable(GL_TEXTURE_2D);
		break;
	}

	//front triangle
	glBegin(GL_TRIANGLES);
	Vec3 nf = CalcNormal(f1, f2, f3);
	glNormal3f(nf.x, nf.y, nf.z);

	glTexCoord2f(0.0f, 0.0f); glVertex3f(f1.x, f1.y, f1.z);
	glTexCoord2f(1.0f, 0.0f); glVertex3f(f2.x, f2.y, f2.z);
	glTexCoord2f(0.5f, 1.0f); glVertex3f(f3.x, f3.y, f3.z);
	glEnd();

	// back triangle
	glBegin(GL_TRIANGLES);
	Vec3 nb = CalcNormal(b3, b2, b1);
	glNormal3f(nb.x, nb.y, nb.z);

	glTexCoord2f(0.5f, 1.0f); glVertex3f(b3.x, b3.y, b3.z);
	glTexCoord2f(1.0f, 0.0f); glVertex3f(b2.x, b2.y, b2.z);
	glTexCoord2f(0.0f, 0.0f); glVertex3f(b1.x, b1.y, b1.z);
	glEnd();

	//bottom face
	glBegin(GL_QUADS);
	Vec3 nBottom = { 0.0f, -1.0f, 0.0f };
	glNormal3f(nBottom.x, nBottom.y, nBottom.z);

	glTexCoord2f(0, 0); glVertex3f(b1.x, b1.y, b1.z);
	glTexCoord2f(1, 0); glVertex3f(b2.x, b2.y, b2.z);
	glTexCoord2f(1, 1); glVertex3f(f2.x, f2.y, f2.z);
	glTexCoord2f(0, 1); glVertex3f(f1.x, f1.y, f1.z);
	glEnd();

	//left face
	glBegin(GL_QUADS);
	Vec3 nLeft = CalcNormal(b1, f1, f3);
	glNormal3f(nLeft.x, nLeft.y, nLeft.z);

	glTexCoord2f(0, 0); glVertex3f(b1.x, b1.y, b1.z);
	glTexCoord2f(1, 0); glVertex3f(f1.x, f1.y, f1.z);
	glTexCoord2f(1, 1); glVertex3f(f3.x, f3.y, f3.z);
	glTexCoord2f(0, 1); glVertex3f(b3.x, b3.y, b3.z);
	glEnd();

	//right face
	glBegin(GL_QUADS);
	Vec3 nRight = CalcNormal(f2, b2, b3);
	glNormal3f(nRight.x, nRight.y, nRight.z);

	glTexCoord2f(0, 0); glVertex3f(f2.x, f2.y, f2.z);
	glTexCoord2f(1, 0); glVertex3f(b2.x, b2.y, b2.z);
	glTexCoord2f(1, 1); glVertex3f(b3.x, b3.y, b3.z);
	glTexCoord2f(0, 1); glVertex3f(f3.x, f3.y, f3.z);
	glEnd();

	glPopMatrix();
	glBindTexture(GL_TEXTURE_2D, 0);
}

//6
void DrawFrustumBox(float bottomWidth, float bottomDepth, float topWidth, float topDepth, float height,
	float tx, float ty, float tz, float rx, float ry, float rz, float r, float g, float b, GLuint texture = 0)
{
	float bw = bottomWidth * 0.5f;
	float bd = bottomDepth * 0.5f;
	float tw = topWidth * 0.5f;
	float td = topDepth * 0.5f;

	// -------- vertices --------
	Vec3 b1 = { -bw, 0,  bd };
	Vec3 b2 = { bw, 0,  bd };
	Vec3 b3 = { bw, 0, -bd };
	Vec3 b4 = { -bw, 0, -bd };

	Vec3 t1 = { -tw, height,  td };
	Vec3 t2 = { tw, height,  td };
	Vec3 t3 = { tw, height, -td };
	Vec3 t4 = { -tw, height, -td };

	glPushMatrix();
	glTranslatef(tx, ty, tz);
	glRotatef(rx, 1, 0, 0);
	glRotatef(ry, 0, 1, 0);
	glRotatef(rz, 0, 0, 1);

	glColor3f(r, g, b);
	SetMaterial(r, g, b);

	switch (currentTextureID)
	{
	case 6:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, blackmetalTexture); // 对应 6
		break;
	case 7:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, metalTexture); // 对应 7
		break;
	case 8:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, rustTexture); // 对应 8
		break;
	case 9:
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, oldmetalTexture); // 对应 9
		break;
	default:
		// 如果传入的不是 7, 8, 9，则不使用贴图
		glDisable(GL_TEXTURE_2D);
		break;
	}

	// -------- sides --------
	glBegin(GL_QUADS);

	// Front (+Z)
	Vec3 nF = CalcNormal(b1, b2, t2);
	glNormal3f(nF.x, nF.y, nF.z);
	glTexCoord2f(0, 0); glVertex3f(b1.x, b1.y, b1.z);
	glTexCoord2f(1, 0); glVertex3f(b2.x, b2.y, b2.z);
	glTexCoord2f(1, 1); glVertex3f(t2.x, t2.y, t2.z);
	glTexCoord2f(0, 1); glVertex3f(t1.x, t1.y, t1.z);

	// Right (+X)
	Vec3 nR = CalcNormal(b2, b3, t3);
	glNormal3f(nR.x, nR.y, nR.z);
	glTexCoord2f(0, 0); glVertex3f(b2.x, b2.y, b2.z);
	glTexCoord2f(1, 0); glVertex3f(b3.x, b3.y, b3.z);
	glTexCoord2f(1, 1); glVertex3f(t3.x, t3.y, t3.z);
	glTexCoord2f(0, 1); glVertex3f(t2.x, t2.y, t2.z);

	// Back (-Z)
	Vec3 nB = CalcNormal(b3, b4, t4);
	glNormal3f(nB.x, nB.y, nB.z);
	glTexCoord2f(0, 0); glVertex3f(b3.x, b3.y, b3.z);
	glTexCoord2f(1, 0); glVertex3f(b4.x, b4.y, b4.z);
	glTexCoord2f(1, 1); glVertex3f(t4.x, t4.y, t4.z);
	glTexCoord2f(0, 1); glVertex3f(t3.x, t3.y, t3.z);

	// Left (-X)
	Vec3 nL = CalcNormal(b4, b1, t1);
	glNormal3f(nL.x, nL.y, nL.z);
	glTexCoord2f(0, 0); glVertex3f(b4.x, b4.y, b4.z);
	glTexCoord2f(1, 0); glVertex3f(b1.x, b1.y, b1.z);
	glTexCoord2f(1, 1); glVertex3f(t1.x, t1.y, t1.z);
	glTexCoord2f(0, 1); glVertex3f(t4.x, t4.y, t4.z);

	glEnd();

	// -------- top --------
	glBegin(GL_QUADS);
	glNormal3f(0, 1, 0);
	glTexCoord2f(0, 0); glVertex3f(t1.x, t1.y, t1.z);
	glTexCoord2f(1, 0); glVertex3f(t2.x, t2.y, t2.z);
	glTexCoord2f(1, 1); glVertex3f(t3.x, t3.y, t3.z);
	glTexCoord2f(0, 1); glVertex3f(t4.x, t4.y, t4.z);
	glEnd();

	// -------- bottom --------
	glBegin(GL_QUADS);
	glNormal3f(0, -1, 0);
	glTexCoord2f(0, 0); glVertex3f(b1.x, b1.y, b1.z);
	glTexCoord2f(1, 0); glVertex3f(b2.x, b2.y, b2.z);
	glTexCoord2f(1, 1); glVertex3f(b3.x, b3.y, b3.z);
	glTexCoord2f(0, 1); glVertex3f(b4.x, b4.y, b4.z);
	glEnd();

	glPopMatrix();
	glBindTexture(GL_TEXTURE_2D, 0);
}

//Control
void init() {
	glClearColor(0.53f, 0.81f, 0.92f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	gluPerspective(50.67, 1, 0.1, 500.0);

	glEnable(GL_NORMALIZE);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
}

void ControlView() {
	glRotatef(cameraAngleX, 1.0f, 0.0f, 0.0f);
	glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);
	glTranslatef(-playerX, playerY, playerZ);

}

void LightControl() {

	//Lighting
	if (lightOn)
	{
		glEnable(GL_LIGHTING);
		glEnable(GL_LIGHT0);
	}
	else
	{
		glDisable(GL_LIGHTING);
	}

	glLightfv(GL_LIGHT0, GL_AMBIENT, ambientLight);
	glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);

	glPushMatrix();
	glLoadIdentity();
	glLightfv(GL_LIGHT0, GL_POSITION, diffuseLight1Position);
	glPopMatrix();

	glPushMatrix();
	glTranslatef(diffuseLight1Position[0], diffuseLight1Position[1], diffuseLight1Position[2]);

	DrawSphere(0.1f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
	glPopMatrix();
}

void setCamera()
{
	glEnable(GL_DEPTH_TEST);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	switch (cameraMode)
	{
	case 0:
		// 正常移动视角：使用 glFrustum 模拟
		glFrustum(-0.1, 0.1, -0.1, 0.1, 0.1, 800.0);
		break;
	case 1:
		// 机器人胸口仰视视角：使用标准透视
		gluPerspective(60.0f, 1.0f, 0.1f, 200.0f);
		break;
	case 2:
		// 远距离视角：扩大正交范围，确保能看全
		glOrtho(-30, 30, -30, 30, -200, 200);
		break;
	}

	glMatrixMode(GL_MODELVIEW);

	switch (cameraMode)
	{
	case 0:
	{
		// 正常自由移动视角
		ControlView();
		break;
	}
	case 1:
	{
		// 从胸口正下方看上去机器人的头
		// 1. 定位到胸口前方位置 (机器人中心 Y 约在 1.4-5.0 之间)
		glTranslatef(0.0f, -3.5f, -6.0f);
		// 2. 向上倾斜视角 (绕X轴负转，模拟抬头看)
		glRotatef(-45.0f, 1.0f, 0.0f, 0.0f);
		// 3. 保留鼠标左右旋转方便观察
		glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);
		break;
	}
	case 2:
	{
		// 远距离看机器人的视角
		// 1. 大量后退，并稍微提升高度
		glTranslatef(0.0f, -8.0f, -80.0f);
		// 2. 轻微下俯视，产生宏伟感
		glRotatef(15.0f, 1.0f, 0.0f, 0.0f);
		// 3. 允许鼠标自由旋转查看全身
		glRotatef(cameraAngleY, 0.0f, 1.0f, 0.0f);
		glRotatef(cameraAngleX, 1.0f, 0.0f, 0.0f);
		break;
	}
	}
}

//Weapon
void drawShield() {
	glPushMatrix();
	//盾牌白色外边框
	DrawFrustumBox(4.0f, 0.5f, 3.0f, 0.5f, 7.5f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 1.0f, 1.0f, 1.0f);

	//盾牌红色
	DrawFrustumBox(3.6f, 0.3f, 2.7f, 0.3f, 7.1f, 0.0f, 0.2f, 0.2f, 0, 0, 0, 0.8f, 0.0f, 0.0f);

	//盾牌上部的观察窗
	DrawCube(1.2f, 0.6f, 0.1f, -0.6f, 0.0f, 0.3f, 0, 0, 0, 0.1f, 0.1f, 0.1f);

	//黄色星
	glPushMatrix();
	glTranslatef(0.0f, 4.0f, 0.35f);
	//垂直部分
	DrawPyramid(0.4f, 1.5f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 1.0f, 0.8f, 0.0f);
	DrawPyramid(0.4f, 1.5f, 0.0f, 0.0f, 0.0f, 180, 0, 0, 1.0f, 0.8f, 0.0f);
	//水平部分
	DrawPyramid(0.4f, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0, 90, 1.0f, 0.8f, 0.0f);
	DrawPyramid(0.4f, 1.0f, 0.0f, 0.0f, 0.0f, 0, 0, -90, 1.0f, 0.8f, 0.0f);
	glPopMatrix();

	//盾牌内侧握把
	DrawCylinder(0.3f, 1.0f, 0.0f, 3.0f, -1.0f, 0, 0, 0, 0.2f, 0.2f, 0.2f);
	glPopMatrix();
}

void drawBeamSaber() {
	glPushMatrix();
	//剑柄
	DrawCylinder(0.2f, 1.2f, 0.0f, 0.0f, 0.0f, -90, 0, 0, 0.7f, 0.7f, 0.7f);
	//剑柄顶部
	DrawSphere(0.22f, 0.0f, 1.2f, 0.0f, 0, 0, 0, 0.4f, 0.4f, 0.4f);

	//光束部分
	glPushAttrib(GL_LIGHTING_BIT);

	glDisable(GL_LIGHTING); //let saber like lighting
	DrawCon(0.18f, 0.05f, 7.5f, 16, 16, 0.0f, 1.2f, 0.0f, -90, 0, 0, 1.0f, 0.4f, 0.7f, 0);
	
	glPopAttrib();
	glPopMatrix();
}


//Robot
//thigh - knee - calf - foot
//thigh - 大腿
void drawThigh() {

	glPushMatrix();

	//大腿根
	DrawSphere(0.55f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.8f);

	//大腿
	DrawCube(0.8f, 2.2f, 0.8f, -0.4f, -2.2f, -0.4f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	//大腿线
	DrawCube(0.1f, 1.5f, 0.4f, -0.5f, -1.8f, -0.2f, 0, 0, 0, 0.9f, 0.9f, 0.9f);
	DrawCube(0.1f, 1.5f, 0.4f, 0.4f, -1.8f, -0.2f, 0, 0, 0, 0.9f, 0.9f, 0.9f);

	glPopMatrix();
}
//knee - 膝盖
void drawKnee() {

	glPushMatrix();

	//膝盖关节
	DrawSphere(0.55f, 0.0f, -0.1f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.8f);

	//核心红色组件
	DrawCube(1.0f, 1.0f, 1.0f, -0.5f, -0.4f, -0.7f, 45.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f);

	//膝盖两侧
	DrawCube(0.15f, 0.7f, 0.5f, -0.65f, -0.2f, -0.25f, 0, 0, 0, 0.8f, 0.8f, 0.8f);
	DrawCube(0.15f, 0.7f, 0.5f, 0.5f, -0.2f, -0.25f, 0, 0, 0, 0.8f, 0.8f, 0.8f);

	// 膝盖金字塔
	DrawPyramid(0.8f, 0.5f, 0.5f, -0.25f, 0.0f, 0, 0, -90, 0.9f, 0.9f, 0.9f); // 左
	DrawPyramid(0.8f, 0.5f, -0.5f, -0.25f, 0.0f, 0, 0, 90, 0.9f, 0.9f, 0.9f);  // 右

	// 最外层膝盖(白色)
	DrawTriPrism(0.7f, 1.0f, 0.3f, 0.0f, 0.0f, 0.55f, 0, 0, 0, 1.0f, 1.0f, 1.0f);

	glPopMatrix();
}
//calf - 小腿
void drawCalf() {
	glPushMatrix();

	// 小腿 
	// 小腿主甲
	DrawCube(1.1f, 2.8f, 1.2f, -0.55f, -2.8f, -0.6f, 0, 0, 0, 1.0f, 1.0f, 1.0f);

	//小腿后置主推进引擎
	DrawCube(0.6f, 0.9f, 0.5f, -0.3f, -1.8f, -1.1f, 15, 0, 0, 0.3f, 0.3f, 0.3f);
	DrawCon(0.2f, 0.05f, 0.3f, 32, 32, 0, -2.0f, -0.9f, -75, 0, 0, 0.1f, 0.1f, 0.1f);

	glPopMatrix();
}
//foot - 脚
void drawFoot() {

	glPushMatrix();
	//脚踝与脚掌 

	// 前置液压动力管
	DrawCylinder(0.08f, 0.7f, -0.25f, 0.1f, 0.6f, 45, 0, 0, 0.2f, 0.2f, 0.2f);
	DrawCylinder(0.08f, 0.7f, 0.25f, 0.1f, 0.6f, 45, 0, 0, 0.2f, 0.2f, 0.2f);

	// 脚踝护甲
	DrawCube(1.3f, 0.4f, 0.8f, -0.65f, 0.1f, 0.3f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	// 脚踝关节球
	DrawSphere(0.45f, 0, 0, 0, 0, 0, 0, 0.2f, 0.2f, 0.2f);

	// 红色后脚掌
	DrawCube(1.4f, 0.7f, 1.0f, -0.7f, -0.7f, -1.2f, 0, 0, 0, 1.0f, 0.1f, 0.1f);
	// 红色前脚掌
	DrawCube(1.4f, 0.7f, 0.5f, -0.7f, -0.7f, 0.3f, 0, 0, 0, 1.0f, 0.1f, 0.1f);
	// 脚尖
	//DrawCube(1.2f, 0.4f, 0.5f, -0.6f, -0.7f, 1.0f, 0, 0, 0, 0.8f, 0.0f, 0.0f);
	DrawTriPrism(1.2f, 0.7f, 0.6f, -0.35f, -0.7f, 1.2f, 0, 90, 0, 0.8f, 0.0f, 0.0f);
	DrawTriPrism(1.2f, 0.7f, 0.6f, 0.35f, -0.7f, 1.2f, 0, 90, 0, 0.8f, 0.0f, 0.0f);
	glPopMatrix();

}

void drawLeftLeg() {

	glPushMatrix();
	glRotatef(leftThighX, 1, 0, 0);//thigh animation use
	glRotatef(leftThighY, 0, 1, 0);//thigh animation use
	drawThigh();

	glPushMatrix();
	glTranslatef(0, -2.2f, 0);
	glRotatef(leftKneeAngle, 1, 0, 0);//knee animation use
	drawKnee();

	glPushMatrix();
	glTranslatef(0, -0.5f, 0);
	drawCalf();

	glPushMatrix();
	glTranslatef(0, -2.8f, 0);
	drawFoot();

	glPopMatrix();

	glPopMatrix();
	glPopMatrix();
	glPopMatrix();

}

void drawRightLeg() {

	glPushMatrix();
	glRotatef(rightThighX, 1, 0, 0);//thigh animation use
	glRotatef(rightThighY, 0, 1, 0);
	drawThigh();

	glPushMatrix();
	glTranslatef(0, -2.2f, 0);
	glRotatef(rightKneeAngle, 1, 0, 0);//knee animation use
	drawKnee();

	glPushMatrix();
	glTranslatef(0, -0.5f, 0);
	drawCalf();

	glPushMatrix();
	glTranslatef(0, -2.8f, 0);
	drawFoot();

	glPopMatrix();

	glPopMatrix();
	glPopMatrix();
	glPopMatrix();

}


//upper arm - 上臂
void drawUpperArm() {
	glPushMatrix();

	// 肩甲
	DrawCube(2.0f, 1.6f, 2.2f, -1.1f, -0.2f, -1.1f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	// 前肩部黄色
	DrawCube(1.2f, 0.2f, 0.8f, -0.8f, 1.0f, 1.0f, 90, 0, 0, 1.0f, 0.8f, 0.0f);
	// 后肩部黄色
	DrawCube(1.2f, 0.2f, 0.8f, -0.8f, 1.0f, -1.2f, 90, 0, 0, 1.0f, 0.8f, 0.0f);
	// 上肩胛刺 红色
	DrawTriPrism(0.5f, 1.4f, 1.0f, -1.2f, 1.65f, 0.0f, 0, 0, -100, 1.0f, 0.0f, 0.0f);
	//侧面喷气
	DrawCube(0.3f, 0.6f, 1.0f, -1.3f, 0.2f, -0.5f, 0, 0, 0, 0.2f, 0.2f, 0.2f);

	//大臂
	//大臂主体
	DrawCube(0.8f, 1.5f, 0.8f, -0.4f, -1.5f, -0.4f, 0, 0, 0, 1.0f, 1.0f, 1.0f);


	glPopMatrix();
}
//elbow - 手肘
void drawElbow() {

	//肘关节
	glPushMatrix();
	//核心
	DrawSphere(0.45f, 0, 0, 0, 0, 0, 0, 0.2f, 0.2f, 0.2f);
	//护盖左右
	DrawCylinder(0.4f, 0.2f, -0.5f, 0, 0, 0, 90, 0, 0.8f, 0.8f, 0.8f);
	DrawCylinder(0.4f, 0.2f, 0.3f, 0, 0, 0, 90, 0, 0.8f, 0.8f, 0.8f);

	glPopMatrix();
}
//forearm - 小臂
void drawForearm() {

	glPushMatrix();

	//手臂
	//内臂
	DrawCube(0.8f, 1.5f, 0.8f, -0.4f, -1.5f, -0.4f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	// 手臂装甲
	DrawCube(1.1f, 2.0f, 1.1f, -0.55f, -2.25f, -0.55f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	// 红色装饰)
	DrawCube(1.2f, 0.4f, 1.2f, -0.6f, -0.75f, -0.6f, 0, 0, 0, 1.0f, 0.1f, 0.1f);
	// 外侧护甲
	DrawCube(0.4f, 1.6f, 1.4f, -0.85f, -2.05f, -0.7f, 0, 0, 0, 0.8f, 0.8f, 0.8f);


	glPopMatrix();
}
//wrist - 手腕
void drawWrist() {

	glPushMatrix();

	//手腕
	DrawCube(0.8f, 0.6f, 0.8f, -0.4f, -0.6f, -0.4f, 0, 0, 0, 0.2f, 0.2f, 0.2f);
	//装甲连接
	DrawCube(0.9f, 0.2f, 0.7f, -0.45f, -0.4f, -0.35f, 0, 0, 0, 1.0f, 1.0f, 1.0f);

	//手掌
	DrawCube(1.0f, 0.8f, 1.0f, -0.5f, -1.4f, -0.5f, 0, 0, 0, 0.2f, 0.2f, 0.2f);

	//守备护甲
	DrawCube(1.1f, 0.4f, 0.9f, -0.55f, -1.0f, -0.45f, 0, 0, 0, 1.0f, 1.0f, 1.0f);



	glPopMatrix();
}
//hand - 手掌
void drawHand() {
	glPushMatrix();

	//手指
	float fingerSpacing = 0.22f;
	for (int i = 0; i < 4; i++) {
		glPushMatrix();
		glTranslatef(-0.35f + (i * fingerSpacing), -0.8f, 0.3f);
		glRotatef(20, 1, 0, 0);

		//指段 1
		DrawCube(0.18f, 0.5f, 0.2f, 0, -0.4f, 0, 0, 0, 0, 0.3f, 0.3f, 0.3f);

		//指段 2
		glTranslatef(0, -0.3f, 0.05f);
		glRotatef(60, 1, 0, 0);
		DrawCube(0.179f, 0.4f, 0.2f, 0, -0.3f, 0, 0, 0, 0, 0.25f, 0.25f, 0.25f);

		//拇指
		glTranslatef(0, -0.35f, -0.2f);
		glRotatef(45, 1, 0, 0);
		DrawCube(0.178f, 0.4f, 0.2f, 0, -0.3f, 0, 0, 0, 0, 0.25f, 0.25f, 0.25f);
		glPopMatrix();
	}

	glPopMatrix();
}

void drawRightArm() {

	glPushMatrix();
	glRotatef(rightShoulderX, 1, 0, 0);//animation use
	glRotatef(rightShoulderY, 0, 1, 0);
	drawUpperArm();

	glPushMatrix();

	glTranslatef(0, -1.6f, 0);
	glRotatef(rightElbowAngle, 1, 0, 0); //animation use
	drawElbow();


	glPushMatrix();
	glTranslatef(0, -0.2f, 0);

	drawForearm();

	glPushMatrix();
	glTranslatef(0, -2.0f, 0);

	glRotatef(rightWristX, 0, 1, 0); //animation use
	glRotatef(rightWristY, 0, 1, 0); //animation use
	drawWrist();

	glTranslatef(0, -0.6f, 0);
	glRotatef(-90, 0, 1, 0);
	drawHand();

	glPushMatrix();
	glTranslatef(0, -0.9f, 0);
	glRotatef(-90, 0, 0, 1);
	drawBeamSaber();
	glPopMatrix();

	glPopMatrix();
	glPopMatrix();
	glPopMatrix();
	glPopMatrix();

}

void drawLeftArm() {

	glPushMatrix();

	glRotatef(leftShoulderX, 1, 0, 0);//animation use
	glRotatef(leftShoulderY, 0, 1, 0);
	glPushMatrix();

	glRotatef(180, 0, 1, 0);
	drawUpperArm();

	glPopMatrix();

	glPushMatrix();

	glTranslatef(0, -1.6f, 0);
	glRotatef(leftElbowAngle, 1, 0, 0); //animation use
	drawElbow();

	glPushMatrix();
	glTranslatef(0, -0.2f, 0);

	glRotatef(180, 0, 1, 0);
	drawForearm();

	glPushMatrix();
	glTranslatef(-1.8f, 2.2f, 0.0f);
	glRotatef(90, 0, 1, 0);
	glRotatef(180, 1, 0, 0);
	drawShield();
	glPopMatrix();

	glPushMatrix();
	glTranslatef(0, -2.0f, 0);
	glRotatef(leftWristX, 1, 0, 0); //animation use
	glRotatef(leftWristY, 0, 1, 0); //animation use
	drawWrist();
	glTranslatef(0, -0.6f, 0);
	glRotatef(270, 0, 1, 0);
	drawHand();
	glPopMatrix();
	glPopMatrix();
	glPopMatrix();
	glPopMatrix();

}


//head - 头部
void drawHead() {
	//头
	glPushMatrix();

	//内部
	DrawCube(1.4f, 1.4f, 1.3f, -0.7f, 0.1f, -0.8f, 0, 0, 0, 0.1f, 0.1f, 0.1f);

	//头壳
	//左
	DrawCube(0.15f, 1.4f, 1.2f, -0.85f, 0.1f, -0.4f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	//右
	DrawCube(0.15f, 1.4f, 1.2f, 0.7f, 0.1f, -0.4f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	//后
	DrawCube(1.4f, 1.5f, 0.15f, -0.7f, 0.1f, -0.95f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	//后后
	DrawCube(1.0f, 1.2f, 0.3f, -0.5f, 0.1f, -1.1f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	//右后
	DrawTriPrism(1.0f, 0.5f, 1.5f, 0.65f, 0.8f, -0.5f, -90, 0, -15, 1.0f, 1.0f, 1.0f);
	//左后
	DrawTriPrism(1.0f, 0.5f, 1.5f, -0.7f, 0.8f, -0.5f, -90, 0, 15, 1.0f, 1.0f, 1.0f);
	//上
	DrawCube(1.6f, 0.2f, 1.5f, -0.8f, 1.41f, -0.7f, 0, 0, 0, 1.0f, 1.0f, 1.0f);

	//头角
	//后头角
	DrawTriPrism(0.5f, 0.5f, 0.5f, 0.0f, 1.5f, -0.21f, 0, 90, 25, 1.0f, 1.0f, 1.0f);
	//中
	DrawFrustumBox(0.5f, 0.7f, 0.3f, 0.7f, 0.5f, 0.0f, 1.5f, 0.35f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	//绿灯
	DrawCube(0.3f, 0.2f, 0.1f, -0.15f, 1.75f, 0.65f, 0, 0, 0, 0.1f, 1.0f, 0.1f);

	//V字天线
	//左
	DrawPyramid(0.2f, 2.0f, -0.1f, 1.8f, 0.55f, 0, 0, 60, 1.0f, 0.8f, 0.0f);
	//右
	DrawPyramid(0.2f, 2.0f, 0.1f, 1.8f, 0.55f, 0, 0, -60, 1.0f, 0.8f, 0.0f);

	//脸罩
	DrawFrustumBox(1.4f, 0.6f, 0.6f, 0.6f, 0.25f, 0.0f, 0.45f, 0.6f, 90, 0, 0, 1.0f, 1.0f, 1.0f);
	DrawCube(0.4f, 0.05f, 0.05f, -0.2f, 0.65f, 0.82f, 0, 0, 0, 0.1f, 0.1f, 0.1f);
	DrawCube(0.4f, 0.05f, 0.05f, -0.2f, 0.55f, 0.82f, 0, 0, 0, 0.1f, 0.1f, 0.1f);
	//嘴
	DrawFrustumBox(0.3f, 0.4f, 0.15f, 0.0f, 0.3f, 0.0f, 0.35f, 0.8f, 90, 0, 0, 1.0f, 0.1f, 0.1f);
	//眼睛
	DrawFrustumBox(0.25f, 0.1f, 0.4f, 0.1f, 0.11f, -0.35f, 1.0f, 0.55f, 0, 0, -15, 0.0f, 1.0f, 0.0f);
	DrawFrustumBox(0.25f, 0.1f, 0.4f, 0.1f, 0.11f, 0.35f, 1.0f, 0.55f, 0, 0, 15, 0.0f, 1.0f, 0.0f);
	glPopMatrix();
}

//body - 身体
void drawBody() {
	glPushMatrix();

	//躯干
	// 腹部

	DrawCube(2.4f, 2.4f, 1.4f, -1.2f, 0.0f, -0.7f, 0, 0, 0, 1.0f, 0.1f, 0.1f);
	//腹部两侧
	DrawCube(0.3f, 1.8f, 0.5f, -1.5f, 0.3f, -0.2f, 0, 0, 0, 0.3f, 0.3f, 0.3f);
	DrawCube(0.3f, 1.8f, 0.5f, 1.2f, 0.3f, -0.2f, 0, 0, 0, 0.3f, 0.3f, 0.3f);
	//腰部 白色装甲
	DrawCube(4.0f, 0.6f, 1.5f, -2.0f, 0.8f, -0.75f, 0, 0, 0, 1.0f, 1.0f, 1.0f);

	// 胸部
	glPushMatrix();
	glTranslatef(0, 1.8f, 0);
	// 蓝色
	DrawCube(5.8f, 3.5f, 2.4f, -2.9f, 0.0f, -1.2f, 0, 0, 0, 0.1f, 0.1f, 1.0f);

	// 胸部白色挡
	DrawCube(6.2f, 0.5f, 1.0f, -3.1f, 2.99f, -0.5f, 0, 0, 0, 1.0f, 1.0f, 1.0f);

	// 黄色排气口 
	// 内部深灰色
	DrawCube(1.2f, 1.3f, 0.1f, -2.3f, 1.6f, 1.25f, 0, 0, 0, 0.2f, 0.2f, 0.2f);
	DrawCube(1.2f, 1.3f, 0.1f, 1.1f, 1.6f, 1.25f, 0, 0, 0, 0.2f, 0.2f, 0.2f);
	// 外部黄色
	DrawCube(1.4f, 1.5f, 0.3f, -2.4f, 1.5f, 1.21f, 0, 0, 0, 1.0f, 0.8f, 0.0f);
	DrawCube(1.4f, 1.5f, 0.3f, 1.0f, 1.5f, 1.21f, 0, 0, 0, 1.0f, 0.8f, 0.0f);

	//颈部与肩部
	DrawCylinder(0.5f, 0.5f, 0, 3.7f, 0, 90, 0, 0, 0.3f, 0.3f, 0.3f); // 颈部

	// 肩挡板
	DrawCylinder(0.6f, 0.8f, -3.3f, 2.0f, 0, 0, 90, 0, 0.2f, 0.2f, 0.2f);
	DrawCylinder(0.6f, 0.8f, 2.6f, 2.0f, 0, 0, 90, 0, 0.2f, 0.2f, 0.2f);
	//肩关节
	DrawCube(0.8f, 0.8f, 1.2f, -3.2f, 1.6f, -0.6f, 0, 0, 0, 0.1f, 0.1f, 0.8f);
	DrawCube(0.8f, 0.8f, 1.2f, 2.4f, 1.6f, -0.6f, 0, 0, 0, 0.1f, 0.1f, 0.8f);

	//驾驶
	// 底层黑色
	DrawCube(1.3f, 1.4f, 0.1f, -0.65f, 0.6f, 1.21f, 0, 0, 0, 0.1f, 0.1f, 0.1f);
	// 红色主盖板
	DrawCube(1.1f, 1.2f, 0.4f, -0.55f, 0.7f, 1.2f, 0, 0, 0, 1.0f, 0.0f, 0.0f);


	// 背部背包
	DrawCube(3.0f, 2.5f, 0.8f, -1.5f, 0.5f, -2.0f, 0, 0, 0, 0.2f, 0.2f, 0.2f);
	// 推进喷口
	//外壳
	DrawCube(0.6f, 1.2f, 0.6f, -1.2f, 0.5f, -2.6f, 0, 0, 0, 0.3f, 0.3f, 0.3f);
	DrawCube(0.6f, 1.2f, 0.6f, 0.6f, 0.5f, -2.6f, 0, 0, 0, 0.3f, 0.3f, 0.3f);
	// 圆柱喷口
	DrawCon(0.25f, 0.05f, 0.3f, 32, 32, -0.9f, 0.35f, -2.35f, -90, 0, 0, 0.1f, 0.1f, 0.1f);
	DrawCon(0.25f, 0.05f, 0.3f, 32, 32, 0.9f, 0.35f, -2.35f, -90, 0, 0, 0.1f, 0.1f, 0.1f);

	//斜向大炮 
	for (int i = 0; i < 2; i++) {
		float cannonX = (i == 0) ? -1.8f : 1.2f;
		float tiltAngle = (i == 0) ? 15.0f : -15.0f;

		glPushMatrix();

		glTranslatef(cannonX, 2.8f, -1.8f);


		glRotatef(-70.0f, 1, 0, 0);
		glRotatef(tiltAngle, 0, 0, 1);

		//炮塔基
		DrawCube(0.6f, 0.6f, 0.8f, 0, 0, 0, 0, 0, 0, 0.4f, 0.4f, 0.4f);

		// 大炮
		// 炮身
		DrawCube(0.5f, 0.4f, 4.0f, 0.05f, 0.1f, 0.0f, 0, 0, 0, 0.2f, 0.2f, 0.2f);
		// 炮管
		DrawCylinder(0.15f, 4.2f, 0.3f, 0.3f, 0.0f, 0, 0, 0, 0.5f, 0.5f, 0.5f);

		// 炮
		glPushMatrix();
		glTranslatef(0.3f, 0.3f, 4.2f);
		DrawSphere(0.2f, 0, 0, 0, 0, 0, 0, 1.0f, 0.0f, 0.0f);
		glPopMatrix();

		glPopMatrix();
	}

	glPopMatrix();
	glPopMatrix();
}

//Waist - 腰部
void drawWaist() {

	glPushMatrix();
	//腰部连接
	//大腿连接
	DrawCube(3.0f, 0.6f, 0.6f, -1.5f, -0.3f, -0.3f, 0, 0, 0, 0.8f, 0.8f, 0.8f);

	//下腰
	DrawFrustumBox(2.4f, 1.6f, 2.0f, 1.2f, 0.9f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0.9f, 0.9f, 0.9f);

	//上腰
	DrawFrustumBox(1.8f, 1.2f, 1.4f, 0.9f, 0.5f, 0.0f, 0.9f, 0.0f, 0, 0, 0, 0.8f, 0.8f, 0.85f);

	//裤裆 - 红色
	DrawFrustumBox(1.1f, 0.6f, 0.9f, 0.4f, 1.4f, 0.0f, -0.4f, 0.75f, -10, 0, 0, 1.0f, 0.0f, 0.0f);

	//X字装饰
	glPushMatrix();
	glTranslatef(0.0f, 0.3f, 0.8f);
	//左X
	DrawCube(0.1f, 0.4f, 0.05f, -0.15f, 0.0f, 0.0f, -15, 0, -45, 1.0f, 0.9f, 0.0f);
	//右X
	DrawCube(0.1f, 0.4f, 0.05f, 0.1f, -0.05f, 0.0f, -15, 0, 45, 1.0f, 0.9f, 0.0f);
	glPopMatrix();

	//左前裙甲 - 白色
	glPushMatrix();
	glRotatef(leftWaistArmor, 1, 0, 0);
	glTranslatef(1.2f, 0.7f, 0.5f);
	glRotatef(5, 0, 0, 1);
	DrawCube(1.4f, 1.8f, 0.3f, -0.7f, -1.8f, 0.0f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	//左前裙甲黄色装饰
	DrawFrustumBox(0.9f, 0.7f, 0.4f, 0.3f, 0.05f, 0.0f, -0.5f, 0.31f, 90, 0, 0, 1.0f, 0.8f, 0.0f);
	glPopMatrix();

	//右前裙甲 - 白色
	glPushMatrix();
	glRotatef(rightWaistArmor, 1, 0, 0);
	glTranslatef(-1.2f, 0.7f, 0.5f);
	glRotatef(-5, 0, 0, 1);
	DrawCube(1.4f, 1.8f, 0.3f, -0.7f, -1.8f, 0.0f, 0, 0, 0, 1.0f, 1.0f, 1.0f);
	//右前裙甲黄色装饰
	DrawFrustumBox(0.9f, 0.7f, 0.4f, 0.3f, 0.05f, 0.05f, -0.5f, 0.31f, 90, 0, 0, 1.0f, 0.8f, 0.0f);
	glPopMatrix();


	//左侧裙甲
	glPushMatrix();
	glTranslatef(1.9f, 0.2f, 0.0f);
	DrawFrustumBox(1.5f, 1.0f, 0.4f, 0.6f, 0.2f, 0.0f, 0.0f, 0.0f, 0, 0, -75, 1.0f, 1.0f, 1.0f);
	glPopMatrix();
	//右侧裙甲
	glPushMatrix();
	glTranslatef(-1.9f, 0.2f, 0.0f);
	DrawFrustumBox(1.5f, 1.0f, 0.35f, 0.6f, 0.2f, 0.0f, 0.0f, 0.0f, 0, 0, 75, 1.0f, 1.0f, 1.0f);
	glPopMatrix();

	//后裙甲
	DrawCube(3.0f, 1.6f, 0.3f, -1.5f, -0.7f, -1.0f, 15, 0, 0, 0.95f, 0.95f, 0.95f);


	glPopMatrix();

}


void drawRobot() {

	glPushMatrix();

	//HEAD
	glPushMatrix();
	glRotatef(headXoffset, 1, 0, 0);//animation use
	glRotatef(headYoffset, 0, 1, 0);
	glTranslatef(0, 6.7f, 0.2f);
	drawHead();
	glPopMatrix();

	//BODY
	glPushMatrix();
	glTranslatef(0, 1.4f, 0);
	glRotatef(bodyXoffset, 1, 0, 0);
	glRotatef(bodyYoffset, 0, 1, 0);
	drawBody();

	//RIGHT HAND
	glPushMatrix();
	glTranslatef(-3.9f, 3.2f, 0);
	drawRightArm();
	glPopMatrix();

	//LEFT HAND
	glPushMatrix();
	glTranslatef(3.9f, 3.2f, 0);
	drawLeftArm();
	glPopMatrix();

	glPopMatrix();

	//WAIST
	glPushMatrix();
	glRotatef(waistXoffset, 1, 0, 0);
	glRotatef(waistYoffset, 0, 1, 0);
	drawWaist();

	//RIGHT LEG
	glPushMatrix();
	glTranslatef(-1.5f, -0.3, 0);
	drawLeftLeg();
	glPopMatrix();
	//LEFT LEG
	glPushMatrix();
	glTranslatef(1.5f, -0.3, 0);
	drawRightLeg();
	glPopMatrix();

	glPopMatrix();
	glPopMatrix();
	glPopMatrix();
}



void Display() //render
{
	//initialize
	init();

	//-----------------setup--------------------------------------
	//light
	LightControl();
	//camera
	setCamera();

	//---------------------------------------------------------------
	//animation

	UpdateAnimation(deltaTime);

	//---------------------------------------------------------------
	//draw

	//glLoadIdentity();
	drawRobot();

	//---------------------------------------------------------------
	glPushMatrix();


	glPopMatrix();

	//--------------------------------
	//	End of OpenGL drawing
	//--------------------------------
}
//--------------------------------------------------------------------

int main(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow)
{
	WNDCLASSEX wc;
	ZeroMemory(&wc, sizeof(WNDCLASSEX));

	wc.cbSize = sizeof(WNDCLASSEX);
	wc.hInstance = GetModuleHandle(NULL);
	wc.lpfnWndProc = WindowProcedure;
	wc.lpszClassName = WINDOW_TITLE;
	wc.style = CS_HREDRAW | CS_VREDRAW;

	if (!RegisterClassEx(&wc)) return false;

	HWND hWnd = CreateWindow(WINDOW_TITLE, WINDOW_TITLE, WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT, 800, 800,
		NULL, NULL, wc.hInstance, NULL);

	//--------------------------------
	//	Initialize window for OpenGL
	//--------------------------------

	HDC hdc = GetDC(hWnd);

	//	initialize pixel format for the window
	InitPixelFormat(hdc);

	//	get an openGL context
	HGLRC hglrc = wglCreateContext(hdc);

	//	make context current
	if (!wglMakeCurrent(hdc, hglrc)) return false;

	//--------------------------------
	//	End initialization
	//--------------------------------

	textureSetup();

	ShowWindow(hWnd, nCmdShow);

	MSG msg;
	ZeroMemory(&msg, sizeof(msg));

	while (true)
	{
		if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT) break;

			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		Display();

		SwapBuffers(hdc);
	}

	//free memory
	deleteTexture();

	UnregisterClass(WINDOW_TITLE, wc.hInstance);

	return true;
}
//--------------------------------------------------------------------