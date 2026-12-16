#include "utils.h"

namespace TestCppArithmetic
{

static asIScriptEngine* CreateEngine(CBufferedOutStream& bout)
{
	asIScriptEngine* engine = asCreateScriptEngine();
	engine->SetMessageCallback(asMETHOD(CBufferedOutStream, Callback), &bout, asCALL_THISCALL);
	engine->SetEngineProperty(asEP_CPP_ARITHMETIC, true);
	engine->RegisterGlobalFunction("void assert(bool)", asFUNCTION(Assert), asCALL_GENERIC);
	return engine;
}

static const char* g_script =
	"int kind(int) { return 1; } \n"
	"int kind(uint) { return 2; } \n"
	"int kind(int64) { return 3; } \n"
	"int kind(uint64) { return 4; } \n"
	"int kind(float) { return 5; } \n"
	"int kind(double) { return 6; } \n"
	"int kind(int8) { return 7; } \n"
	"int kind(uint8) { return 8; } \n"
	"void promotions() \n"
	"{ \n"
	"  uint8 a = 10, b = 20; int16 s = -3; int i = -1; uint u = 1; int64 l = -1; uint64 ul = 1; float f = 1.5f; double d = 0.1; bool yes = true; \n"
	"  assert(a - b == -10); \n"
	"  assert(kind(a - b) == 1); assert(kind(a & b) == 1); assert(kind(a << 1) == 1); assert(kind(s * a) == 1); \n"
	"  assert(kind(i + u) == 2); assert(kind(i & u) == 2); assert(kind(u - 1) == 2); \n"
	"  assert(i + u == 0); assert(u - 2 == 4294967295); \n"
	"  assert(kind(l + u) == 3); assert(kind(l + ul) == 4); assert(kind(l | u) == 3); \n"
	"  assert(kind(u << l + 2) == 2); assert(kind(i >> ul) == 1); \n"
	"  assert(kind(f * 2.0) == 6); assert(kind(f * i) == 5); assert(kind(f * 2.0f) == 5); \n"
	"  assert(kind(-a) == 1); assert(-a == -10); assert(kind(+a) == 1); assert(kind(~a) == 1); assert(~a == -11); \n"
	"  assert(kind(-u) == 2); assert(-u == 4294967295); assert(kind(~i) == 1); assert(kind(-ul) == 4); \n"
	"  assert(kind(yes ? a : i) == 1); assert(kind(yes ? i : u) == 2); assert(kind(yes ? a : b) == 8); assert(kind(yes ? 1 : f) == 5); assert(kind(yes ? f : d) == 6); \n"
	"  assert((yes ? i : f) == -1.0f); \n"
	"  assert(kind(0xff) == 1); assert(kind(0xffffffff) == 2); assert(kind(0x100000000) == 3); assert(kind(0xffffffffffffffff) == 4); \n"
	"  assert(kind(0xffffffff - 0x7fffffff) == 2); \n"
	"  assert(!(i < u)); assert(l < u); assert(!(l < ul)); assert(s < a); assert(a > i); \n"
	"  a -= 30; assert(a == 236); a <<= 1; assert(a == 216); a += 100; assert(a == 60); \n"
	"  int8 top = 127; top++; assert(top == -128); ++top; assert(top == -127); \n"
	"  u = 0; u--; assert(u == 4294967295); u++; assert(u == 0); u *= 3; \n"
	"} \n"
	"void shifts() \n"
	"{ \n"
	"  int i = -8; int64 l = -16; uint u = 0xfffffff8; int one = 1; int8 b = -4; \n"
	"  assert(i >> one == -4); assert(l >> one == -8); assert(u >> one == 0x7ffffffc); assert(b >> one == -2); \n"
	"  assert(-8 >> 1 == -4); assert(0xfffffff8 >> 1 == 0x7ffffffc); assert(i >>> one == -4); \n"
	"  i >>= 1; assert(i == -4); assert(one << 31 == -2147483647 - 1); assert(-1 << 4 == -16); \n"
	"} \n"
	"void floats() \n"
	"{ \n"
	"  float zero = 0; float inf = 1.0f / zero; float nan = zero / zero; double dz = 0; double dnan = dz / dz; \n"
	"  assert(inf > 1e38f); assert(inf == inf); assert(inf >= inf); assert(-inf < inf); \n"
	"  assert(nan != nan); assert(!(nan == nan)); assert(!(nan < 1)); assert(!(nan <= 1)); assert(!(nan > 1)); assert(!(nan >= 1)); \n"
	"  assert(!(1 < nan)); assert(!(1 > nan)); assert(!(nan > zero)); assert(!(dnan > dz)); assert(!(dnan >= dz)); assert(dnan != dz); \n"
	"  bool taken = false; if (nan > 1) taken = true; if (nan >= 1) taken = true; while (nan > 1) { taken = true; break; } assert(!taken); \n"
	"  assert(2.0f > 1.0f && zero < 1 && 1 > zero && zero >= 0 && zero <= 0); \n"
	"  assert(1.0f / 0.0f == inf); \n"
	"} \n"
	"void conversions() \n"
	"{ \n"
	"  float f = -0.5f; double d = 4294967295.5; float big = 3000000000.0f; \n"
	"  assert(uint(f) == 0); assert(uint8(f) == 0); assert(uint(d) == 4294967295); assert(uint(big) == 3000000000); assert(uint(3000000000.0f) == 3000000000); \n"
	"  assert(int8(-128.5f) == -128); f = -128.5f; assert(int8(f) == -128); f = 255.5f; assert(uint8(f) == 255); \n"
	"  d = 18446744073709549568.0; assert(uint64(d) == 18446744073709549568); assert(uint64(18446744073709549568.0) == 18446744073709549568); \n"
	"} \n"
	"void compares() { assert(-2147483647 - 1 < 1); int low = -2147483647 - 1; assert(low < 1); } \n";

struct SError
{
	const char* code;
	const char* exception;
};

static const SError g_errors[] = {
	{"int a = 2147483647; a = a + 1;", "2147483647 + 1 doesn't fit in int"},
	{"int a = 2147483647; int b = 1; a = b + a;", "1 + 2147483647 doesn't fit in int"},
	{"int a = -2147483647; a = a - 2;", "-2147483647 - 2 doesn't fit in int"},
	{"int a = 65536; a = a * a;", "65536 * 65536 doesn't fit in int"},
	{"int a = 65536; a *= 65536;", "65536 * 65536 doesn't fit in int"},
	{"int a = 2147483647; a++;", "2147483647 + 1 doesn't fit in int"},
	{"int a = 2147483647; int b = ++a;", "2147483647 + 1 doesn't fit in int"},
	{"int a = -2147483647 - 1; a--;", "-2147483648 - 1 doesn't fit in int"},
	{"int a = -2147483647 - 1; a = -a;", "-(-2147483648) doesn't fit in int"},
	{"int64 a = 9223372036854775807; a = a + 1;", "9223372036854775807 + 1 doesn't fit in int64"},
	{"int64 a = -9223372036854775807; a = a - 2;", "-9223372036854775807 - 2 doesn't fit in int64"},
	{"int64 a = 4294967296; a = a * a;", "4294967296 * 4294967296 doesn't fit in int64"},
	{"int64 a = 9223372036854775807; a++;", "9223372036854775807 + 1 doesn't fit in int64"},
	{"uint16 a = 65535; int b = a * a;", "65535 * 65535 doesn't fit in int"},
	{"int a = 7; int b = 0; a = a / b;", "7 divided by zero"},
	{"int a = 7; int b = 0; a = a % b;", "7 divided by zero"},
	{"uint a = 4294967295; uint b = 0; a = a / b;", "4294967295 divided by zero"},
	{"int64 a = -7; int b = 0; a = a / b;", "-7 divided by zero"},
	{"int a = -2147483647 - 1; int b = -1; a = a / b;", "-2147483648 divided by -1 doesn't fit in int"},
	{"int64 a = -9223372036854775807 - 1; int b = -1; a = a % b;", "-9223372036854775808 divided by -1 doesn't fit in int64"},
	{"int a = 1; int b = 32; a = a << b;", "shift by 32, but the value has 32 bits"},
	{"int a = 1; a = a << 33;", "shift by 33, but the value has 32 bits"},
	{"int a = 1; int b = -1; a = a >> b;", "shift by -1, but the value has 32 bits"},
	{"uint8 a = 1; int64 b = 4294967297; a <<= b;", "shift by 4294967297, but the value has 32 bits"},
	{"uint a = 1; uint b = 32; a = a >> b;", "shift by 32, but the value has 32 bits"},
	{"uint64 a = 1; uint b = 64; a >>= b;", "shift by 64, but the value has 64 bits"},
	{"float a = 1e20f; int b = int(a);", "1e+20 doesn't fit in int"},
	{"double a = -1; uint b = uint(a);", "-1 doesn't fit in uint"},
	{"float a = 300; uint8 b = uint8(a);", "300 doesn't fit in uint8"},
	{"float a = 0; a = a / a; int64 b = int64(a);", "nan doesn't fit in int64"},
	{"double a = 1e20; uint64 b = uint64(a);", "1e+20 doesn't fit in uint64"},
};

bool Test()
{
	bool fail = false;
	int r;
	CBufferedOutStream bout;

	for (int optimize = 0; optimize < 2; ++optimize)
	{
		bout.buffer = "";
		asIScriptEngine* engine = CreateEngine(bout);
		engine->SetEngineProperty(asEP_OPTIMIZE_BYTECODE, optimize);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test", g_script);
		r = mod->Build();
		if (r < 0)
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}
		else
		{
			const char* calls[] = {"promotions()", "shifts()", "floats()", "conversions()", "compares()"};
			for (const char* call : calls)
			{
				r = ExecuteString(engine, call, mod);
				if (r != asEXECUTION_FINISHED)
				{
					PRINTF("%s failed (optimize %d)\n", call, optimize);
					TEST_FAILED;
				}
			}
		}
		for (const SError& error : g_errors)
		{
			asIScriptContext* ctx = engine->CreateContext();
			r = ExecuteString(engine, error.code, mod, ctx);
			if (r != asEXECUTION_EXCEPTION || std::string(ctx->GetExceptionString()) != error.exception)
			{
				PRINTF("%s: %d '%s'\n", error.code, r, r == asEXECUTION_EXCEPTION ? ctx->GetExceptionString() : "");
				TEST_FAILED;
			}
			ctx->Release();
		}
		engine->ShutDownAndRelease();
	}

	{
		bout.buffer = "";
		asIScriptEngine* engine = CreateEngine(bout);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test",
			"void f() \n"
			"{ \n"
			"  int a = 2147483647 + 1; \n"
			"  int b = -(-2147483647 - 1); \n"
			"  int64 c = 4294967296 * 4294967296; \n"
			"  int d = (-2147483647 - 1) / -1; \n"
			"  int e = 1 << 32; \n"
			"  int g = int(1e20); \n"
			"  int h = 1 / 0; \n"
			"} \n");
		r = mod->Build();
		if (r >= 0)
			TEST_FAILED;
		if (bout.buffer != "test (1, 1) : Info    : Compiling void f()\n"
		                   "test (3, 22) : Error   : 2147483647 + 1 doesn't fit in int\n"
		                   "test (4, 11) : Error   : -(-2147483648) doesn't fit in int\n"
		                   "test (5, 24) : Error   : 4294967296 * 4294967296 doesn't fit in int64\n"
		                   "test (6, 29) : Error   : -2147483648 divided by -1 doesn't fit in int\n"
		                   "test (7, 13) : Error   : shift by 32, but the value has 32 bits\n"
		                   "test (8, 11) : Error   : 1e+20 doesn't fit in int\n"
		                   "test (9, 13) : Error   : Divide by zero\n")
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}
		engine->ShutDownAndRelease();
	}

	{
		bout.buffer = "";
		asIScriptEngine* engine = CreateEngine(bout);
		if (engine->GetEngineProperty(asEP_CPP_ARITHMETIC) != 1)
			TEST_FAILED;
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test", "int add(int a) { a++; a = a * 2 - 1; return a + 2147483640; }");
		r = mod->Build();
		if (r < 0)
			TEST_FAILED;
		CBytecodeStream stream(__FILE__ "1");
		mod->SaveByteCode(&stream);
		mod = engine->GetModule("loaded", asGM_ALWAYS_CREATE);
		r = mod->LoadByteCode(&stream);
		if (r < 0)
			TEST_FAILED;
		r = ExecuteString(engine, "assert(add(1) == 2147483643)", mod);
		if (r != asEXECUTION_FINISHED)
			TEST_FAILED;
		asIScriptContext* ctx = engine->CreateContext();
		r = ExecuteString(engine, "add(10)", mod, ctx);
		if (r != asEXECUTION_EXCEPTION || std::string(ctx->GetExceptionString()) != "21 + 2147483640 doesn't fit in int")
			TEST_FAILED;
		ctx->Release();
		engine->ShutDownAndRelease();
	}

	return fail;
}

}
