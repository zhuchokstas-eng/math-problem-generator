FROM python:3.12-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    g++ \
    texlive-latex-base \
    texlive-latex-recommended \
    texlive-latex-extra \
    texlive-lang-cyrillic \
    texlive-fonts-recommended \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

COPY main.cpp .
RUN g++ -O2 -o program main.cpp

COPY app.py .
COPY templates/ templates/

RUN mkdir -p generated

EXPOSE 5000
CMD ["python3", "app.py"]
