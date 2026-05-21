// cfk recommend command - Recommend C/C++ stack

import { Command } from 'commander';
import { printJson, ExitCode } from '../utils/mod.js';
import { makeDecision, DecisionInput } from '../../shared/decisionEngine.js';

interface RecommendOptions {
  language?: 'c' | 'cpp';
  projectType?: 'library' | 'cli' | 'service' | 'embedded' | 'game' | 'header-only';
  platforms?: string;
  json?: boolean;
  performanceCritical?: boolean;
  embedded?: boolean;
  libraryAbiStable?: boolean;
  safetyLevel?: 'minimal' | 'mvp' | 'production';
}

export const command = new Command('recommend')
  .description('Recommend C/C++ stack from flags or config')
  .option('--language <c|cpp>', 'Programming language (c or cpp)')
  .option('--project-type <type>', 'Project type: library, cli, service, embedded, game, header-only')
  .option('--platforms <list>', 'Comma-separated platforms: linux,macos,windows')
  .option('--performance-critical', 'Enable performance-critical recommendations')
  .option('--embedded', 'Target embedded platform')
  .option('--library-abi-stable', 'Library with stable ABI requirements')
  .option('--safety-level <level>', 'Safety level: minimal, mvp, production')
  .option('--json', 'Output as JSON')
  .action(async (opts: RecommendOptions) => {
    const language = (opts.language || 'cpp') as 'c' | 'cpp';
    const projectType = (opts.projectType || 'cli') as DecisionInput['projectType'];
    const platformsStr = opts.platforms || 'linux,macos,windows';
    const platforms = platformsStr.split(',').map(p => p.trim()) as DecisionInput['targetPlatforms'];

    const decisionInput: DecisionInput = {
      language,
      projectType,
      targetPlatforms: platforms,
      performanceCritical: opts.performanceCritical ?? false,
      embedded: opts.embedded ?? projectType === 'embedded',
      libraryAbiStable: opts.libraryAbiStable ?? false,
      safetyLevel: opts.safetyLevel as DecisionInput['safetyLevel'] || 'mvp',
    };

    const decision = makeDecision(decisionInput);

    const recommendation = {
      language: {
        standard: decision.recommendedStandard,
        features: language === 'c'
          ? ['-fstack-protector', '-D_FORTIFY_SOURCE=2']
          : ['RAII', 'Smart pointers', 'std::optional'],
      },
      buildSystem: { type: decision.buildSystem, version: '3.21+', presets: ['debug', 'release', 'asan', 'ubsan'] },
      dependencyManager: decision.dependencyManager,
      template: decision.template,
      testing: { framework: decision.testingFramework, coverage: 'lcov + gcov' },
      staticAnalysis: ['clang-tidy', 'cppcheck'],
      platforms: platforms.map(p => ({ id: p, toolchain: p === 'windows' ? 'MSVC' : p === 'macos' ? 'Clang' : 'GCC/Clang' })),
      qualityGates: {
        mvp: {
          clangFormat: 'llvm-ish',
          clangTidy: language === 'c' ? 'c-safe' : 'cpp-modern',
          sanitizers: decision.sanitizerProfile === 'none' ? [] : decision.sanitizerProfile.split('+'),
          compilerWarnings: decision.warningProfile,
        },
        production: {
          clangFormat: 'llvm-ish',
          clangTidy: language === 'c' ? 'c-safe' : 'cpp-strict',
          sanitizers: decision.sanitizerProfile === 'none' ? [] : decision.sanitizerProfile.split('+'),
          compilerWarnings: decision.warningProfile,
        },
      },
      decisionEngine: {
        notes: decision.notes,
        risks: decision.risks,
        staticAnalysisProfile: decision.staticAnalysisProfile,
        sanitizerProfile: decision.sanitizerProfile,
        warningProfile: decision.warningProfile,
      },
    };

    const output = {
      success: true,
      language,
      projectType,
      platforms,
      recommendation,
      summary: `Recommended stack for ${language} ${projectType} project targeting ${platforms.join(', ')}`,
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== Stack Recommendation ===\n');
      console.log(`Language: ${language}`);
      console.log(`Project Type: ${projectType}`);
      console.log(`Platforms: ${platforms.join(', ')}`);
      console.log(`\nRecommended Standard: ${decision.recommendedStandard}`);
      console.log(`Build System: ${decision.buildSystem}`);
      console.log(`Dependency Manager: ${decision.dependencyManager}`);
      console.log(`Template: ${decision.template}`);
      console.log(`Testing: ${decision.testingFramework}`);
      console.log(`\nStatic Analysis Profile: ${decision.staticAnalysisProfile}`);
      console.log(`Sanitizer Profile: ${decision.sanitizerProfile}`);
      console.log(`Warning Profile: ${decision.warningProfile}`);
      if (decision.notes.length > 0) {
        console.log(`\nNotes:\n  - ${decision.notes.join('\n  - ')}`);
      }
      if (decision.risks.length > 0) {
        console.log(`\nRisks:\n  - ${decision.risks.join('\n  - ')}`);
      }
      console.log(`\nCI Matrix:\n  - ${decision.ciMatrix.join('\n  - ')}`);
      console.log('');
    }

    process.exit(ExitCode.Success);
  });