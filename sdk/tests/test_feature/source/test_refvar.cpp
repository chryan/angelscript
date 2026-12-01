#include "utils.h"

namespace TestRefVar
{

struct Point
{
	float x;
	float y;
};

static int g_value = 0;

static void GetValue_Generic(asIScriptGeneric* gen)
{
	gen->SetReturnAddress(&g_value);
}

static int g_inspected = 0;

static void InspectRef_Generic(asIScriptGeneric*)
{
	asIScriptContext* ctx = asGetActiveContext();
	asIScriptFunction* func = ctx->GetFunction(0);
	for (asUINT n = 0; n < func->GetVarCount(); n++)
	{
		const char* name;
		func->GetVar(n, &name);
		if (name && strcmp(name, "r") == 0 && ctx->IsVarInScope(n, 0))
			g_inspected = *(int*)ctx->GetAddressOfVar(n, 0);
	}
}

struct Bag
{
	int items[3];
};

static Bag g_bag = {{1, 2, 3}};

static void Bag_Construct(asIScriptGeneric* gen)
{
	new (gen->GetObject()) Bag{{1, 2, 3}};
}

static void Bag_Destruct(asIScriptGeneric*)
{
}

static void Bag_ForBegin(asIScriptGeneric* gen)
{
	gen->SetReturnDWord(0);
}

static void Bag_ForEnd(asIScriptGeneric* gen)
{
	gen->SetReturnByte(*(asUINT*)gen->GetAddressOfArg(0) >= 3);
}

static void Bag_ForNext(asIScriptGeneric* gen)
{
	gen->SetReturnDWord(*(asUINT*)gen->GetAddressOfArg(0) + 1);
}

static void Bag_ForValue(asIScriptGeneric* gen)
{
	Bag* bag = (Bag*)gen->GetObject();
	gen->SetReturnAddress(&bag->items[*(asUINT*)gen->GetAddressOfArg(0)]);
}

static void GetBag_Generic(asIScriptGeneric* gen)
{
	gen->SetReturnAddress(&g_bag);
}

static asIScriptEngine* CreateEngine(CBufferedOutStream& bout, bool enable)
{
	asIScriptEngine* engine = asCreateScriptEngine();
	engine->SetMessageCallback(asMETHOD(CBufferedOutStream, Callback), &bout, asCALL_THISCALL);
	engine->SetEngineProperty(asEP_ALLOW_REFERENCE_VARIABLES, enable);
	RegisterScriptArray(engine, false);
	engine->RegisterGlobalFunction("void assert(bool)", asFUNCTION(Assert), asCALL_GENERIC);
	engine->RegisterObjectType("Point", sizeof(Point), asOBJ_VALUE | asOBJ_POD | asOBJ_APP_CLASS);
	engine->RegisterObjectProperty("Point", "float x", asOFFSET(Point, x));
	engine->RegisterObjectProperty("Point", "float y", asOFFSET(Point, y));
	engine->RegisterGlobalFunction("int &getValue()", asFUNCTION(GetValue_Generic), asCALL_GENERIC);
	engine->RegisterGlobalFunction("void inspectRef()", asFUNCTION(InspectRef_Generic), asCALL_GENERIC);
	engine->RegisterObjectType("Bag", sizeof(Bag), asOBJ_VALUE | asOBJ_APP_CLASS_CD);
	engine->RegisterObjectBehaviour("Bag", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(Bag_Construct), asCALL_GENERIC);
	engine->RegisterObjectBehaviour("Bag", asBEHAVE_DESTRUCT, "void f()", asFUNCTION(Bag_Destruct), asCALL_GENERIC);
	engine->RegisterObjectMethod("Bag", "uint opForBegin() const", asFUNCTION(Bag_ForBegin), asCALL_GENERIC);
	engine->RegisterObjectMethod("Bag", "bool opForEnd(uint) const", asFUNCTION(Bag_ForEnd), asCALL_GENERIC);
	engine->RegisterObjectMethod("Bag", "uint opForNext(uint) const", asFUNCTION(Bag_ForNext), asCALL_GENERIC);
	engine->RegisterObjectMethod("Bag", "int &opForValue(uint)", asFUNCTION(Bag_ForValue), asCALL_GENERIC);
	engine->RegisterObjectMethod("Bag", "const int &opForValue(uint) const", asFUNCTION(Bag_ForValue), asCALL_GENERIC);
	engine->RegisterGlobalFunction("Bag &getBag()", asFUNCTION(GetBag_Generic), asCALL_GENERIC);
	return engine;
}

static const char* g_script =
	"class C { int v = 0; Point p; } \n"
	"void locals() \n"
	"{ \n"
	"  int x = 1; \n"
	"  int &r = x; \n"
	"  r = 5; \n"
	"  assert(x == 5); \n"
	"  r += 1; \n"
	"  assert(x == 6); \n"
	"  int &r2 = r; \n"
	"  r2 = 9; \n"
	"  assert(x == 9); \n"
	"  const int &c = x; \n"
	"  x = 3; \n"
	"  assert(c == 3); \n"
	"  int &a = x, b = x; \n"
	"  a = 1; \n"
	"  assert(b == 1); \n"
	"} \n"
	"void objects() \n"
	"{ \n"
	"  Point p; \n"
	"  p.x = 0; p.y = 0; \n"
	"  float &px = p.x; \n"
	"  px = 2; \n"
	"  assert(p.x == 2); \n"
	"  Point &rp = p; \n"
	"  rp.y = 3; \n"
	"  assert(p.y == 3); \n"
	"  C obj; \n"
	"  int &v = obj.v; \n"
	"  v = 4; \n"
	"  assert(obj.v == 4); \n"
	"  C &ro = obj; \n"
	"  ro.v = 5; \n"
	"  assert(obj.v == 5); \n"
	"  float &opx = obj.p.x; \n"
	"  opx = 1.5f; \n"
	"  assert(obj.p.x == 1.5f); \n"
	"  C@ h = obj; \n"
	"  C &fromHandle = h; \n"
	"  fromHandle.v = 6; \n"
	"  assert(obj.v == 6); \n"
	"  int &g = getValue(); \n"
	"  g = 7; \n"
	"} \n"
	"void arrays() \n"
	"{ \n"
	"  array<int> a = {1, 2, 3}; \n"
	"  int &e = a[1]; \n"
	"  e = 20; \n"
	"  assert(a[1] == 20); \n"
	"  auto &e0 = a[0]; \n"
	"  e0 = 10; \n"
	"  assert(a[0] == 10); \n"
	"  foreach (int &item : a) \n"
	"    item *= 2; \n"
	"  assert(a[0] == 20 && a[1] == 40 && a[2] == 6); \n"
	"  int sum = 0; \n"
	"  foreach (const int &item, uint i : a) \n"
	"    sum += item + i; \n"
	"  assert(sum == 69); \n"
	"  array<C> objs(2); \n"
	"  foreach (C &o : objs) \n"
	"    o.v = 8; \n"
	"  assert(objs[0].v == 8 && objs[1].v == 8); \n"
	"  array<Point> pts(2); \n"
	"  foreach (auto &pt : pts) \n"
	"    pt.x = 4; \n"
	"  assert(pts[0].x == 4 && pts[1].x == 4); \n"
	"} \n"
	"void ranges() \n"
	"{ \n"
	"  Bag b; \n"
	"  foreach (int &v : b) \n"
	"    v *= 10; \n"
	"  int sum = 0; \n"
	"  foreach (const int &v : b) \n"
	"    sum += v; \n"
	"  assert(sum == 60); \n"
	"  const Bag &cb = b; \n"
	"  foreach (const int &v : cb) \n"
	"    sum += v; \n"
	"  assert(sum == 120); \n"
	"  foreach (int &v : getBag()) \n"
	"    v += 1; \n"
	"} \n"
	"void rangefor() \n"
	"{ \n"
	"  array<int> a = {1, 2, 3}; \n"
	"  for (int &item : a) \n"
	"    item *= 2; \n"
	"  assert(a[0] == 2 && a[2] == 6); \n"
	"  int sum = 0; \n"
	"  for (const int &item : a) \n"
	"    sum += item; \n"
	"  assert(sum == 12); \n"
	"  for (auto &item : a) \n"
	"    item += 1; \n"
	"  assert(a[0] == 3 && a[2] == 7); \n"
	"  int copied = 0; \n"
	"  for (int item : a) \n"
	"  { item = 100; copied += item; } \n"
	"  assert(a[0] == 3 && copied == 300); \n"
	"  sum = 0; \n"
	"  for (auto [item, i] : a) \n"
	"  { item += 10; sum += i; } \n"
	"  assert(a[0] == 13 && a[1] == 15 && a[2] == 17 && sum == 3); \n"
	"  for (const auto [item, i] : a) \n"
	"    sum += item; \n"
	"  assert(sum == 3 + 13 + 15 + 17); \n"
	"  Bag b; \n"
	"  for (auto [v] : b) \n"
	"    v *= 2; \n"
	"  sum = 0; \n"
	"  for (const int &v : b) \n"
	"    sum += v; \n"
	"  assert(sum == 12); \n"
	"  int n = 0; \n"
	"  for (int i = 0, j = (n > 0 ? 1 : 2); i < j; i++) \n"
	"    n += 1; \n"
	"  assert(n == 2); \n"
	"} \n"
	"void inspect() \n"
	"{ \n"
	"  int x = 42; \n"
	"  int &r = x; \n"
	"  inspectRef(); \n"
	"} \n"
	"void throws() \n"
	"{ \n"
	"  array<int> a = {1}; \n"
	"  array<int> &ra = a; \n"
	"  C obj; \n"
	"  C &ro = obj; \n"
	"  ra[5] = 1; \n"
	"} \n";

static std::string g_picked;

static void SlotConstruct_Generic(asIScriptGeneric* gen)
{
	*(int*)gen->GetObject() = 0;
}

static void SlotAssign_Generic(asIScriptGeneric* gen)
{
	asIScriptFunction* func = (asIScriptFunction*)gen->GetArgObject(0);
	*(int*)gen->GetObject() = func ? func->GetId() : 0;
	g_picked = func ? func->GetDeclaration() : "";
	if (func)
		func->Release();
	gen->SetReturnAddress(gen->GetObject());
}

static bool RunAll(asIScriptEngine* engine, asIScriptModule* mod)
{
	bool fail = false;
	const char* functions[] = {"locals()", "objects()", "arrays()", "ranges()", "rangefor()", "inspect()"};
	g_bag = Bag{{1, 2, 3}};
	for (asUINT n = 0; n < sizeof(functions) / sizeof(functions[0]); n++)
	{
		int r = ExecuteString(engine, functions[n], mod);
		if (r != asEXECUTION_FINISHED)
		{
			PRINTF("%s didn't finish\n", functions[n]);
			TEST_FAILED;
		}
	}
	if (g_value != 7)
		TEST_FAILED;
	if (g_inspected != 42)
		TEST_FAILED;
	if (g_bag.items[0] != 2 || g_bag.items[1] != 3 || g_bag.items[2] != 4)
		TEST_FAILED;

	int r = ExecuteString(engine, "throws()", mod);
	if (r != asEXECUTION_EXCEPTION)
		TEST_FAILED;
	return fail;
}

bool Test()
{
	bool fail = false;
	int r;
	CBufferedOutStream bout;

	{
		asIScriptEngine* engine = CreateEngine(bout, true);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test", g_script);
		r = mod->Build();
		if (r < 0)
			TEST_FAILED;

		g_value = 0;
		g_inspected = 0;
		if (RunAll(engine, mod))
			TEST_FAILED;

		CBytecodeStream stream("");
		r = mod->SaveByteCode(&stream);
		if (r < 0)
			TEST_FAILED;
		asIScriptModule* loaded = engine->GetModule("loaded", asGM_ALWAYS_CREATE);
		r = loaded->LoadByteCode(&stream);
		if (r < 0)
			TEST_FAILED;

		g_value = 0;
		g_inspected = 0;
		if (RunAll(engine, loaded))
			TEST_FAILED;

		engine->ShutDownAndRelease();

		if (bout.buffer != "")
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}
	}

	{
		bout.buffer = "";
		asIScriptEngine* engine = CreateEngine(bout, true);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test",
			"int g = 0; \n"
			"int &gr = g; \n");
		r = mod->Build();
		if (r >= 0)
			TEST_FAILED;
		mod->AddScriptSection("test",
			"int g = 0; \n"
			"class D { int &m = g; } \n");
		r = mod->Build();
		if (r >= 0)
			TEST_FAILED;
		if (bout.buffer != "test (2, 5) : Error   : Only local variables can be declared as references\n"
		                   "test (2, 15) : Error   : Only local variables can be declared as references\n"
		                   "test (2, 23) : Error   : Unexpected token '}'\n")
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}

		bout.buffer = "";
		mod->AddScriptSection("test",
			"int value() { return 1; } \n"
			"void f() \n"
			"{ \n"
			"  int x = 0; \n"
			"  const int cx = value(); \n"
			"  int &a; \n"
			"  int &b = 1; \n"
			"  int &c = x + 1; \n"
			"  int &d = cx; \n"
			"  float &e = x; \n"
			"  int &h = value(); \n"
			"  const int &k = x; \n"
			"  k = 2; \n"
			"} \n");
		r = mod->Build();
		if (r >= 0)
			TEST_FAILED;

		if (bout.buffer != "test (2, 1) : Info    : Compiling void f()\n"
		                   "test (6, 8) : Error   : Reference variable 'a' must be initialized with '='\n"
		                   "test (7, 8) : Error   : Cannot initialize a reference variable with a temporary value\n"
		                   "test (8, 8) : Error   : Cannot initialize a reference variable with a temporary value\n"
		                   "test (9, 8) : Error   : Cannot initialize a non-const reference variable with a read-only value\n"
		                   "test (10, 10) : Error   : Can't implicitly convert from 'int' to 'float&'.\n"
		                   "test (11, 8) : Error   : Cannot initialize a reference variable with a temporary value\n"
		                   "test (13, 3) : Error   : Expression is not an l-value\n")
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
			"  int x = 0; \n"
			"  int &r = x; \n"
			"  array<int> a; \n"
			"  foreach (int &v : a) {} \n"
			"} \n");
		r = mod->Build();
		if (r >= 0)
			TEST_FAILED;

		if (bout.buffer != "test (1, 1) : Info    : Compiling void f()\n"
		                   "test (4, 7) : Error   : Reference variables are not enabled (asEP_ALLOW_REFERENCE_VARIABLES)\n"
		                   "test (6, 16) : Error   : Reference variables are not enabled (asEP_ALLOW_REFERENCE_VARIABLES)\n")
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}

		engine->ShutDownAndRelease();
	}

	// Assigning a function name to a value whose opAssign takes a funcdef handle
	// converts the name to that funcdef, which picks the matching overload
	{
		bout.buffer = "";
		asIScriptEngine* engine = asCreateScriptEngine();
		engine->SetMessageCallback(asMETHOD(CBufferedOutStream, Callback), &bout, asCALL_THISCALL);
		engine->RegisterFuncdef("int Pick(int)");
		engine->RegisterObjectType("Slot", sizeof(int), asOBJ_VALUE | asOBJ_POD);
		engine->RegisterObjectBehaviour("Slot", asBEHAVE_CONSTRUCT, "void f()", asFUNCTION(SlotConstruct_Generic), asCALL_GENERIC);
		engine->RegisterObjectMethod("Slot", "Slot& opAssign(Pick@)", asFUNCTION(SlotAssign_Generic), asCALL_GENERIC);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test",
			"int one(int a) { return a; } \n"
			"int two(int a, int b) { return a + b; } \n"
			"int two(int a) { return a * 2; } \n"
			"void single() { Slot s; s = one; } \n"
			"void overloaded() { Slot s; s = two; } \n");
		r = mod->Build();
		if (r < 0)
			TEST_FAILED;
		g_picked = "";
		if (ExecuteString(engine, "single()", mod) != asEXECUTION_FINISHED || g_picked != "int one(int)")
			TEST_FAILED;
		g_picked = "";
		if (ExecuteString(engine, "overloaded()", mod) != asEXECUTION_FINISHED || g_picked != "int two(int)")
		{
			PRINTF("picked %s\n", g_picked.c_str());
			TEST_FAILED;
		}

		bout.buffer = "";
		mod = engine->GetModule("bad", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("bad",
			"int other(float a) { return 0; } \n"
			"void bad() { Slot s; s = other; } \n");
		r = mod->Build();
		if (r >= 0)
			TEST_FAILED;
		if (bout.buffer != "bad (2, 1) : Info    : Compiling void bad()\n"
		                   "bad (2, 24) : Error   : Can't implicitly convert from 'other' to 'Pick@'.\n")
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}
		engine->ShutDownAndRelease();
	}

	return fail;
}

}
