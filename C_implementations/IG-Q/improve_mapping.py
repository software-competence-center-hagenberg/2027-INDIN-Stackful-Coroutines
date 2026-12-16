import os
import re

def main():
    req_file = 'Case_Requirements.md'
    examples_dir = 'examples'
    
    if not os.path.exists(req_file):
        print(f"Error: {req_file} not found")
        return

    # Parse requirements to get case titles
    # Matches "### #1 Conveyor Belt Control"
    case_map = {}
    with open(req_file, 'r', encoding='utf-8') as f:
        content = f.read()
        matches = re.findall(r'### #(\d+)\s+(.*)', content)
        for num, title in matches:
            case_map[num] = title.strip()

    print(f"Loaded {len(case_map)} case mappings.")

    for filename in os.listdir(examples_dir):
        if filename.endswith(('.h', '.c')):
            # Match case number from filename (e.g., case01_... -> 1)
            match = re.match(r'case(\d+)_', filename)
            if not match:
                continue
            
            case_num_str = match.group(1).lstrip('0')
            if not case_num_str: continue
            case_num = case_num_str
            
            if case_num not in case_map:
                print(f"Warning: No mapping found for case {case_num} ({filename})")
                continue
            
            case_title = case_map[case_num]
            file_path = os.path.join(examples_dir, filename)
            
            with open(file_path, 'r', encoding='utf-8') as f:
                lines = f.readlines()

            # Create the mapping string
            mapping_text = f" * @requirement mapping: Case_Requirements.md -> Section #{case_num} {case_title}\n"
            
            # Find if mapping already exists
            has_mapping = any("@requirement mapping" in line for line in lines)
            
            if not has_mapping:
                # Insert after the first non-empty line or at the top
                inserted = False
                for i in range(len(lines)):
                    if lines[i].strip() and not lines[i].startswith('#'):
                        # Insert before the first line of code/content, after some headers if possible
                        # But for simplicity, let's find the first include or typedef
                        if 'include' in lines[i] or 'typedef' in lines[i] or 'void' in lines[i]:
                            # Insert a block before this
                            lines.insert(i, "\n/**\n * @file " + filename + "\n")
                            lines.insert(i+1, mapping_text + " */\n")
                            inserted = True
                            break
                
                if not inserted:
                    lines.insert(0, f"/**\n * @file {filename}\n{mapping_text} */\n")
                
                with open(file_path, 'w', encoding='utf-8') as f:
                    f.writelines(lines)
                print(f"Updated {filename}")
            else:
                print(f"Skipped {filename} (already has mapping)")

if __name__ == "__main__":
    main()