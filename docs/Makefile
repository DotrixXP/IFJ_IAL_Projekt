DOC = dokumentace
suff = dvi log blg bbl toc aux tmp out vrb synctex.gz fls fdb_latexmk

.PHONY: clean clean-all

$(DOC).pdf: $(DOC).tex
	pdflatex $(DOC)
	pdflatex $(DOC)

clean:
	rm -f $(addprefix $(DOC).,$(suff))

clean-all: clean
	rm -f $(DOC).pdf
