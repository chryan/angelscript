#include "utils.h"

namespace TestStrictOverloads
{

static void Float_Generic(asIScriptGeneric* gen)
{
	gen->SetReturnFloat(gen->GetArgFloat(0) + 1);
}

static void MinInt_Generic(asIScriptGeneric* gen)
{
	int a = (int)gen->GetArgDWord(0);
	int b = (int)gen->GetArgDWord(1);
	gen->SetReturnDWord(asDWORD(a < b ? a : b));
}

static void MinUInt_Generic(asIScriptGeneric* gen)
{
	asDWORD a = gen->GetArgDWord(0);
	asDWORD b = gen->GetArgDWord(1);
	gen->SetReturnDWord(a < b ? a : b);
}

static void MinUInt64_Generic(asIScriptGeneric* gen)
{
	asQWORD a = gen->GetArgQWord(0);
	asQWORD b = gen->GetArgQWord(1);
	gen->SetReturnQWord(a < b ? a : b);
}

static void MinFloat_Generic(asIScriptGeneric* gen)
{
	float a = gen->GetArgFloat(0);
	float b = gen->GetArgFloat(1);
	gen->SetReturnFloat(a < b ? a : b);
}

static void MinDouble_Generic(asIScriptGeneric* gen)
{
	double a = gen->GetArgDouble(0);
	double b = gen->GetArgDouble(1);
	gen->SetReturnDouble(a < b ? a : b);
}

static void Scale_Generic(asIScriptGeneric* gen)
{
	gen->SetReturnFloat(gen->GetArgFloat(1) * 2);
}

static void Deleted_Generic(asIScriptGeneric*)
{
}

static asIScriptEngine* CreateEngine(CBufferedOutStream& bout, bool strict)
{
	asIScriptEngine* engine = asCreateScriptEngine();
	engine->SetMessageCallback(asMETHOD(CBufferedOutStream, Callback), &bout, asCALL_THISCALL);
	engine->SetEngineProperty(asEP_STRICT_NUMERIC_OVERLOADS, strict);
	engine->RegisterGlobalFunction("void assert(bool)", asFUNCTION(Assert), asCALL_GENERIC);
	engine->RegisterGlobalFunction("float next(float)", asFUNCTION(Float_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("double next(double) delete", asFUNCTION(Deleted_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("int min(int, int)", asFUNCTION(MinInt_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("uint min(uint, uint)", asFUNCTION(MinUInt_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("uint64 min(uint64, uint64)", asFUNCTION(MinUInt64_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("float min(float, float)", asFUNCTION(MinFloat_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("double min(double, double)", asFUNCTION(MinDouble_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("float scale(int, float)", asFUNCTION(Scale_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("float scale(uint, float)", asFUNCTION(Scale_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("float single(float)", asFUNCTION(Float_Generic), asCALL_GENERIC);
	return engine;
}

static const char* g_allowed =
	"void exact() \n"
	"{ \n"
	"  assert(next(1.5f) == 2.5f); \n"
	"  uint a = 16777217; \n"
	"  uint b = 16777218; \n"
	"  assert(min(a, b) == 16777217); \n"
	"  uint64 big = 9316702617601; \n"
	"  assert(min(big, big + 1) == big); \n"
	"  assert(min(1.5f, 2.5f) == 1.5f); \n"
	"  assert(min(1.5, 2.5) == 1.5); \n"
	"  assert(scale(1, 0.5) == 1.0f); \n"
	"  assert(single(2) == 3.0f); \n"
	"  assert(single(1.5) == 2.5f); \n"
	"} \n";

bool Test()
{
	bool fail = false;
	int r;
	CBufferedOutStream bout;

	{
		asIScriptEngine* engine = CreateEngine(bout, true);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test", g_allowed);
		r = mod->Build();
		if (r < 0)
			TEST_FAILED;
		r = ExecuteString(engine, "exact()", mod);
		if (r != asEXECUTION_FINISHED)
			TEST_FAILED;
		if (bout.buffer != "")
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}
		engine->ShutDownAndRelease();
	}

	{
		bout.buffer = "";
		asIScriptEngine* engine = CreateEngine(bout, true);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test",
			"void f() \n"
			"{ \n"
			"  double d = 0.5; \n"
			"  next(d); \n"
			"  int i = 1; \n"
			"  next(i); \n"
			"  uint a = 3; \n"
			"  min(a, i); \n"
			"  float x = 3; \n"
			"  min(x, 4); \n"
			"  uint64 big = 9316702617601; \n"
			"  min(big, a); \n"
			"  min(x, 0.5); \n"
			"  int64 wide = 2; \n"
			"  scale(wide, 1.0f); \n"
			"} \n");
		r = mod->Build();
		if (r >= 0)
			TEST_FAILED;
		if (bout.buffer != "test (1, 1) : Info    : Compiling void f()\n"
		                   "test (4, 3) : Error   : 'double next(double)' is deleted\n"
		                   "test (6, 3) : Error   : Multiple matching signatures to 'next(int)'\n"
		                   "test (6, 3) : Info    : float next(float)\n"
		                   "test (6, 3) : Info    : double next(double)\n"
		                   "test (8, 3) : Error   : Calling 'uint min(uint, uint)' would convert an argument to another number type to choose among its overloads; pass the exact type (asEP_STRICT_NUMERIC_OVERLOADS)\n"
		                   "test (10, 3) : Error   : Calling 'float min(float, float)' would convert an argument to another number type to choose among its overloads; pass the exact type (asEP_STRICT_NUMERIC_OVERLOADS)\n"
		                   "test (12, 3) : Error   : Calling 'uint64 min(uint64, uint64)' would convert an argument to another number type to choose among its overloads; pass the exact type (asEP_STRICT_NUMERIC_OVERLOADS)\n"
		                   "test (13, 3) : Error   : Calling 'double min(double, double)' would convert an argument to another number type to choose among its overloads; pass the exact type (asEP_STRICT_NUMERIC_OVERLOADS)\n"
		                   "test (15, 3) : Error   : Calling 'float scale(int, float)' would convert an argument to another number type to choose among its overloads; pass the exact type (asEP_STRICT_NUMERIC_OVERLOADS)\n")
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}
		engine->ShutDownAndRelease();
	}

	{
		bout.buffer = "";
		asIScriptEngine* engine = CreateEngine(bout, false);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test",
			"void f() \n"
			"{ \n"
			"  int i = 1; \n"
			"  assert(single(i) == 2.0f); \n"
			"  uint a = 3; \n"
			"  min(a, i); \n"
			"  double d = 0.5; \n"
			"  next(d); \n"
			"} \n");
		r = mod->Build();
		if (r >= 0)
			TEST_FAILED;
		if (bout.buffer != "test (1, 1) : Info    : Compiling void f()\n"
		                   "test (8, 3) : Error   : 'double next(double)' is deleted\n")
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}
		engine->ShutDownAndRelease();
	}

	{
		bout.buffer = "";
		asIScriptEngine* engine = asCreateScriptEngine();
		engine->SetMessageCallback(asMETHOD(CBufferedOutStream, Callback), &bout, asCALL_THISCALL);
		r = engine->RegisterGlobalFunction("void f() deleted", asFUNCTION(Deleted_Generic), asCALL_GENERIC);
		if (r != asINVALID_DECLARATION)
			TEST_FAILED;
		r = engine->RegisterGlobalFunction("void g() delete", asFUNCTION(Deleted_Generic), asCALL_GENERIC);
		if (r < 0)
			TEST_FAILED;
		if (engine->GetEngineProperty(asEP_STRICT_NUMERIC_OVERLOADS) != 0)
			TEST_FAILED;
		bout.buffer = "";
		engine->ShutDownAndRelease();
	}

	return fail;
}

}
