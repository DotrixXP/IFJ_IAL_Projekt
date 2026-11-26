DOC = dokumentace
suff = dvi log blg bbl toc aux tmp out vrb synctex.gz fls fdb_latexmk

# the PDF is phony too, so it is rebuilt on every make, even when it looks up to date
.PHONY: $(DOC).pdf clean clean-all

$(DOC).pdf: $(DOC).tex
	pdflatex $(DOC)
	pdflatex $(DOC)

clean:
	rm -f $(addprefix $(DOC).,$(suff))

clean-all: clean
	rm -f $(DOC).pdf
