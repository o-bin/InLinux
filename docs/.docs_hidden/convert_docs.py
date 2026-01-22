import os
import subprocess
import markdown

def convert_md_to_pdf(docs_dir="docs"):
    """
    Converts all .md files in the specified directory to .pdf using LibreOffice.
    """
    if not os.path.exists(docs_dir):
        print(f"Directory '{docs_dir}' not found.")
        return

    # Basic CSS for better formatting
    css_styles = """
    <style>
        body {
            font-family: "Liberation Sans", sans-serif;
            line-height: 1.6;
            margin: 40px;
        }
        h1, h2, h3 {
            color: #2c3e50;
        }
        code {
            background-color: #f4f4f4;
            padding: 2px 5px;
            border-radius: 3px;
        }
        pre {
            background-color: #f4f4f4;
            padding: 10px;
            border-radius: 5px;
            overflow-x: auto;
        }
        strong {
            font-weight: bold;
        }
    </style>
    """

    for filename in os.listdir(docs_dir):
        if filename.endswith(".md"):
            filepath = os.path.join(docs_dir, filename)
            html_filepath = filepath.replace(".md", ".html")
            pdf_filepath = filepath.replace(".md", ".pdf")
            
            print(f"Processing {filename}...")

            try:
                # 1. Read Markdown
                with open(filepath, "r", encoding="utf-8") as f:
                    text = f.read()

                # 2. Convert to HTML
                html_body = markdown.markdown(text, extensions=['extra', 'codehilite'])
                
                # 3. Create full HTML document
                html_content = f"""
                <!DOCTYPE html>
                <html>
                <head>
                    <meta charset="utf-8">
                    {css_styles}
                </head>
                <body>
                    {html_body}
                </body>
                </html>
                """

                with open(html_filepath, "w", encoding="utf-8") as f:
                    f.write(html_content)

                # 4. Convert HTML to PDF using LibreOffice
                # --headless: run without GUI
                # --convert-to pdf: target format
                # --outdir: output directory
                cmd = [
                    "libreoffice",
                    "--headless",
                    "--convert-to", "pdf",
                    "--outdir", docs_dir,
                    html_filepath
                ]
                
                print(f"Converting to PDF: {filename}")
                result = subprocess.run(cmd, capture_output=True, text=True)
                
                if result.returncode != 0:
                     print(f"Error converting {filename}: {result.stderr}")
                else:
                    print(f"Successfully created: {pdf_filepath}")

                # 5. Cleanup HTML file
                if os.path.exists(html_filepath):
                    os.remove(html_filepath)

            except Exception as e:
                print(f"Failed to process {filename}: {e}")

    print("All done!")

if __name__ == "__main__":
    convert_md_to_pdf()
