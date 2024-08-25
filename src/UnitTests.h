#pragma once
#include "common.h"

#include "Util/Config/SecretsReader.h"
#include "Util/Config/ModulesReader.h"

class  Source;

class  UnitTests
{
public:
    UnitTests(
    	SecretsReader& secretsConfig,
    	ModulesReader& modulesConfig)
        : mSecretsConfig(secretsConfig)
        , mModulesConfig(modulesConfig)
    {
    }

    void Run();

private:
    void TestSource(Source* source);

	SecretsReader& mSecretsConfig;
	ModulesReader& mModulesConfig;
};
