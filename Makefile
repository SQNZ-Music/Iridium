# make plugin-mac   Mac: Intel und Apple Silicon in einem, Ergebnis in bin/
# make plugin       dieser Rechner (Linux: nur VST3 und App)
B = build
A = $(B)/Osmia_artefacts/Release
JOBS ?= $(shell getconf _NPROCESSORS_ONLN)
# Fehlt CMake, wird es nur in diesen Ordner geladen (python3 kommt mit Apples Kommandozeilen-Werkzeugen)
CMAKE ?= $(shell command -v cmake || echo .venv/bin/cmake)

plugin: $(CMAKE)
	$(CMAKE) -S . -B $(B) -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release $(FLAGS)
	$(CMAKE) --build $(B) -j$(JOBS)
	rm -rf bin && mkdir -p bin
	cp -R $(A)/VST3/Osmia.vst3 bin/
	if [ -d $(A)/AU ]; then cp -R $(A)/AU/Osmia.component $(A)/Standalone/Osmia.app bin/; fi

plugin-mac: FLAGS = "-DCMAKE_OSX_ARCHITECTURES=x86_64;arm64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
plugin-mac: plugin

.venv/bin/cmake:
	python3 -m venv .venv
	.venv/bin/pip install --quiet "cmake<4"

clean:
	rm -rf $(B) bin

.PHONY: plugin plugin-mac clean
