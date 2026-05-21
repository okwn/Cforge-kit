// cfk doctor command - Check development environment

import { Command } from 'commander';
import { execSync } from 'child_process';
import { printJson } from '../utils/mod.js';
import { ExitCode } from '../utils/mod.js';

interface CheckResult {
  name: string;
  version: string | null;
  available: boolean;
  recommendation?: string;
}

function checkCommand(cmd: string): { version: string | null; available: boolean } {
  try {
    const version = execSync(`${cmd} --version 2>/dev/null | head -1`, { stdio: 'pipe' }).toString().trim();
    return { version: version || 'unknown', available: true };
  } catch {
    return { version: null, available: false };
  }
}

function getNodeVersion(): string {
  return process.version.replace('v', '');
}

function getRecommendations(results: CheckResult[]): string[] {
  const recommendations: string[] = [];

  if (!results.find(r => r.name === 'node')) {
    recommendations.push('Install Node.js 18+: https://nodejs.org');
  }
  if (!results.find(r => r.name === 'cmake')) {
    recommendations.push('Install CMake 3.21+: https://cmake.org');
  }
  if (!results.find(r => r.name === 'gcc')) {
    recommendations.push('Install GCC: apt install build-essential (Linux)');
  }
  if (!results.find(r => r.name === 'clang')) {
    recommendations.push('Install Clang: apt install clang (Linux)');
  }
  if (!results.find(r => r.name === 'clang-tidy')) {
    recommendations.push('Install clang-tidy: part of LLVM/Clang installation');
  }
  if (!results.find(r => r.name === 'cppcheck')) {
    recommendations.push('Install cppcheck: apt install cppcheck (Linux)');
  }
  if (!results.find(r => r.name === 'ninja')) {
    recommendations.push('Install Ninja: apt install ninja-build (Linux)');
  }

  return recommendations;
}

export const command = new Command('doctor')
  .description('Check development environment for C/C++ build tools')
  .option('--json', 'Output as JSON')
  .action(async (opts) => {
    const results: CheckResult[] = [];

    // Node.js
    results.push({
      name: 'node',
      version: getNodeVersion(),
      available: true,
    });

    // CMake
    const cmake = checkCommand('cmake');
    results.push({
      name: 'cmake',
      version: cmake.version,
      available: cmake.available,
      recommendation: cmake.available ? undefined : 'Install CMake for cross-platform builds',
    });

    // Ninja
    const ninja = checkCommand('ninja');
    results.push({
      name: 'ninja',
      version: ninja.version,
      available: ninja.available,
      recommendation: ninja.available ? undefined : 'Install Ninja for faster builds',
    });

    // GCC
    const gcc = checkCommand('gcc');
    results.push({
      name: 'gcc',
      version: gcc.version,
      available: gcc.available,
      recommendation: gcc.available ? undefined : 'Install GCC: apt install build-essential',
    });

    // Clang
    const clang = checkCommand('clang');
    results.push({
      name: 'clang',
      version: clang.version,
      available: clang.available,
      recommendation: clang.available ? undefined : 'Install Clang: apt install clang',
    });

    // clang-tidy
    const clangTidy = checkCommand('clang-tidy');
    results.push({
      name: 'clang-tidy',
      version: clangTidy.version,
      available: clangTidy.available,
      recommendation: clangTidy.available ? undefined : 'Install clang-tidy for static analysis',
    });

    // cppcheck
    const cppcheck = checkCommand('cppcheck');
    results.push({
      name: 'cppcheck',
      version: cppcheck.version,
      available: cppcheck.available,
      recommendation: cppcheck.available ? undefined : 'Install cppcheck for static analysis',
    });

    const recommendations = getRecommendations(results);
    const availableCount = results.filter(r => r.available).length;
    const totalCount = results.length;

    const output = {
      success: true,
      summary: `Environment check: ${availableCount}/${totalCount} tools available`,
      results,
      recommendations,
      verdict: availableCount >= 4 ? 'ready' : 'incomplete'
    };

    if (opts.json || (globalThis as { CFK_JSON?: boolean }).CFK_JSON) {
      printJson(output);
    } else {
      console.log('\n=== CForge Kit Environment Check ===\n');
      for (const result of results) {
        const status = result.available ? '✓' : '✗';
        const version = result.version ? ` v${result.version}` : '';
        console.log(`  ${status} ${result.name}${version}`);
        if (result.recommendation) {
          console.log(`    → ${result.recommendation}`);
        }
      }
      console.log(`\n${availableCount}/${totalCount} tools available\n`);
      if (recommendations.length > 0) {
        console.log('Recommendations:');
        for (const rec of recommendations) {
          console.log(`  • ${rec}`);
        }
        console.log('');
      }
    }

    process.exit(ExitCode.Success);
  });