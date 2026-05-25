# Sestaveni semestralni prace SP1 (seriova + paralelni varianta).
#
# Pouziti:
#   make        - prelozi program do ./upp_sp1
#   make run    - prelozi a spusti ukazkove na zakladnim datasetu (paralelne)
#   make clean  - smaze build adresar, binary a vystupy (SVG mapy, vykyvy.csv)

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pthread
LDFLAGS  = -pthread

SRC_DIR   = src
BUILD_DIR = build
TARGET    = upp_sp1

# Vystupy programu (mesicni SVG mapy + vykyvy.csv). Podkladova czmap.svg se NEMAZE.
SVG_OUT   = leden.svg unor.svg brezen.svg duben.svg kveten.svg cerven.svg \
            cervenec.svg srpen.svg zari.svg rijen.svg listopad.svg prosinec.svg

SRCS = $(shell find $(SRC_DIR) -name '*.cpp')
OBJS = $(SRCS:$(SRC_DIR)/%.cpp=$(BUILD_DIR)/%.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: all
	./$(TARGET) meteodata/stanice.csv meteodata/mereni.csv --parallel

clean:
	rm -rf $(BUILD_DIR) $(TARGET)
	rm -f $(SVG_OUT) vykyvy.csv
