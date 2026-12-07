.PHONY: all engine test clean
all: engine
engine:
	node scripts/build.js
test:
	node scripts/build.js --test
clean:
	node -e "require('fs').rmSync('build',{recursive:true,force:true})"
