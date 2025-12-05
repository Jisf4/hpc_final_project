CXX = g++
CXXFLAGS = -std=c++11 -Wall -g -fopenmp
PY = conda run -n CDatos python
HEADER = header
PLOT = plotter
PROGRAM = tsp
PARAMS = 1 2 4 8 16 24
NODES = 5 11 12 15 17
#file := $(file)

target:
	@echo file: $(file)
	@echo numP: $(numP)

all: $(PROGRAM)

$(PROGRAM): $(PROGRAM).cpp
	$(CXX) $(CXXFLAGS) -o $@ $<
	

.PHONY: clean

clean:
	rm -f $(PROGRAM)
	rm -f *.csv


run: $(PROGRAM)
	$(PY) $(HEADER).py
	@for node in $(NODES); do \
		for param in $(PARAMS); do \
			echo "Running $(PROGRAM) with parameter: $$node and $$param"; \
			./$(PROGRAM) $$node $$param; \
			echo "------------------------------"; \
		done; \
	done

plot:
	$(PY) $(PLOT).py
