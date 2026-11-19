module.exports = {
  preset: 'jest-expo',
  rootDir: '.',
  roots: ['<rootDir>/src/__tests__'],
  testMatch: ['**/src/__tests__/**/*.test.ts'],
  testPathIgnorePatterns: ['/node_modules/'],
  clearMocks: true,
};
