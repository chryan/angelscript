#include "utils.h"

namespace TestFlagsEnum
{

static asIScriptEngine* CreateEngine(CBufferedOutStream& bout, bool cppArithmetic)
{
	asIScriptEngine* engine = asCreateScriptEngine();
	engine->SetMessageCallback(asMETHOD(CBufferedOutStream, Callback), &bout, asCALL_THISCALL);
	engine->SetEngineProperty(asEP_CPP_ARITHMETIC, cppArithmetic);
	engine->RegisterGlobalFunction("void assert(bool)", asFUNCTION(Assert), asCALL_GENERIC);
	engine->RegisterEnum("Doors", "uint8", true);
	engine->RegisterEnumValue("Doors", "None", 0);
	engine->RegisterEnumValue("Doors", "Front", 1);
	engine->RegisterEnumValue("Doors", "Back", 2);
	engine->RegisterEnumValue("Doors", "Roof", 128);
	engine->RegisterEnum("Team", "uint8");
	engine->RegisterEnumValue("Team", "Red", 1);
	engine->RegisterEnumValue("Team", "Blue", 2);
	return engine;
}

static const char* g_script =
	"flags enum Hazards : uint16 { None = 0, Ice = 1, Fog = 2, Wind = 4, Storm = Fog | Wind, Top = 0x8000 } \n"
	"flags enum Wide : uint64 { None = 0, Low = 1, High = 0x8000000000000000 } \n"
	"int kind(int) { return 1; } \n"
	"int kind(uint) { return 2; } \n"
	"int kind(Hazards) { return 3; } \n"
	"int kind(Doors) { return 4; } \n"
	"int kind(Wide) { return 5; } \n"
	"int kind(uint64) { return 6; } \n"
	"int kind(int64) { return 7; } \n"
	"void script_flags() \n"
	"{ \n"
	"  assert(kind(Hazards::Ice | Hazards::Wind) == 3); assert(kind(Hazards::Ice & Hazards::Wind) == 3); \n"
	"  assert(kind(Hazards::Ice ^ Hazards::Wind) == 3); assert(kind(~Hazards::Ice) == 3); \n"
	"  assert(Hazards::Storm == (Hazards::Fog | Hazards::Wind)); \n"
	"  Hazards h = Hazards::Ice | Hazards::Wind; \n"
	"  h |= Hazards::Fog; assert(h == (Hazards::Ice | Hazards::Fog | Hazards::Wind)); \n"
	"  h &= ~Hazards::Fog; assert(h == (Hazards::Ice | Hazards::Wind)); \n"
	"  h ^= Hazards::Ice; assert(h == Hazards::Wind); \n"
	"  assert((h & Hazards::Storm) != Hazards::None); assert((h & Hazards::Ice) == Hazards::None); \n"
	"  Hazards all = ~Hazards::None; assert(all == (Hazards::Ice | Hazards::Storm | Hazards::Top | Hazards(0x7ff8))); \n"
	"  Hazards top = Hazards::Top; Hazards rest = ~top; assert((rest & Hazards::Top) == Hazards::None); assert((rest & Hazards::Ice) == Hazards::Ice); \n"
	"} \n"
	"void registered_flags() \n"
	"{ \n"
	"  assert(kind(Doors::Front | Doors::Roof) == 4); \n"
	"  Doors d = Doors::Front | Doors::Roof; d &= ~Doors::Front; assert(d == Doors::Roof); \n"
	"  d = ~Doors::None; assert((d & Doors::Back) == Doors::Back); \n"
	"} \n"
	"void wide_flags() \n"
	"{ \n"
	"  assert(kind(Wide::Low | Wide::High) == 5); \n"
	"  Wide w = Wide::Low | Wide::High; w &= ~Wide::Low; assert(w == Wide::High); \n"
	"} \n"
	"void other_operands() \n"
	"{ \n"
	"  assert(kind(Team::Red | Team::Blue) != 3 && kind(Team::Red | Team::Blue) != 4); \n"
	"  assert(kind(Hazards::Ice | 1) != 3); \n"
	"  int64 lowest = -9223372036854775807 - 1; assert(lowest < 0 && lowest + 1 == -9223372036854775807); \n"
	"} \n";

static const char* g_errors[] = {
	"Hazards h = Hazards::Ice | 1;",
	"Hazards h = Hazards::Ice | Doors::Front;",
	"Doors d = Team::Red | Team::Blue;",
};

static bool RunAll(asIScriptEngine* engine, asIScriptModule* mod, const char* label)
{
	bool fail = false;
	const char* calls[] = {"script_flags()", "registered_flags()", "wide_flags()", "other_operands()"};
	for (const char* call : calls)
	{
		int r = ExecuteString(engine, call, mod);
		if (r != asEXECUTION_FINISHED)
		{
			PRINTF("%s failed (%s)\n", call, label);
			TEST_FAILED;
		}
	}
	return fail;
}

bool Test()
{
	bool fail = false;
	int r;
	CBufferedOutStream bout;

	for (int cpp = 0; cpp < 2; ++cpp)
	{
		for (int optimize = 0; optimize < 2; ++optimize)
		{
			bout.buffer = "";
			asIScriptEngine* engine = CreateEngine(bout, cpp != 0);
			engine->SetEngineProperty(asEP_OPTIMIZE_BYTECODE, optimize);
			asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
			mod->AddScriptSection("test", g_script);
			r = mod->Build();
			if (r < 0)
			{
				PRINTF("%s", bout.buffer.c_str());
				TEST_FAILED;
			}
			else if (RunAll(engine, mod, cpp ? "C++ arithmetic" : "default arithmetic"))
				TEST_FAILED;

			for (const char* code : g_errors)
			{
				bout.buffer = "";
				r = ExecuteString(engine, code, mod);
				if (r >= 0)
				{
					PRINTF("compiled but shouldn't have: %s\n", code);
					TEST_FAILED;
				}
			}
			engine->ShutDownAndRelease();
		}
	}

	for (int cpp = 0; cpp < 2; ++cpp)
	{
		bout.buffer = "";
		asIScriptEngine* engine = CreateEngine(bout, cpp != 0);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test", g_script);
		r = mod->Build();
		if (r < 0)
			TEST_FAILED;
		CBytecodeStream stream("");
		r = mod->SaveByteCode(&stream);
		if (r < 0)
			TEST_FAILED;
		mod->Discard();
		asIScriptModule* loaded = engine->GetModule("loaded", asGM_ALWAYS_CREATE);
		r = loaded->LoadByteCode(&stream);
		if (r < 0)
		{
			PRINTF("%s", bout.buffer.c_str());
			TEST_FAILED;
		}
		else
		{
			if (RunAll(engine, loaded, "loaded bytecode"))
				TEST_FAILED;
			r = ExecuteString(engine, "Hazards h = Hazards::Ice | Hazards::Fog; assert(kind(h | Hazards::Wind) == 3);", loaded);
			if (r != asEXECUTION_FINISHED)
			{
				PRINTF("%s", bout.buffer.c_str());
				TEST_FAILED;
			}
		}
		engine->ShutDownAndRelease();
	}

	{
		bout.buffer = "";
		asIScriptEngine* engine = CreateEngine(bout, true);
		asIScriptModule* mod = engine->GetModule("test", asGM_ALWAYS_CREATE);
		mod->AddScriptSection("test",
			"shared flags enum Shared : uint8 { None = 0, A = 1 } \n");
		r = mod->Build();
		if (r < 0)
			TEST_FAILED;
		asIScriptModule* other = engine->GetModule("other", asGM_ALWAYS_CREATE);
		other->AddScriptSection("other",
			"shared enum Shared : uint8 { None = 0, A = 1 } \n");
		r = other->Build();
		if (r < 0)
			TEST_FAILED;
		if (other->GetTypeIdByDecl("Shared") == mod->GetTypeIdByDecl("Shared"))
		{
			PRINTF("a flags enum and a plain enum with the same name shouldn't be one shared type\n");
			TEST_FAILED;
		}
		engine->ShutDownAndRelease();
	}

	return fail;
}

}
